/* app_display.c - Vẽ 3 màn hình: chính, cài đặt, chỉnh đồng hồ
 *
 * Giao diện nền tối, các thẻ (card) bo góc có màu riêng cho từng cảm biến.
 * Để màn hình không nháy và vẫn nhanh khi SPI chậm:
 *   - phần cố định (khung, nhãn, biểu tượng) chỉ vẽ 1 lần khi đổi màn hình;
 *   - mỗi 0.5 s chỉ vẽ lại con số nào THAY ĐỔI (so với giá trị đã vẽ lần trước).
 */
#include "app_display.h"
#include "bsp_ui.h"
#include <stdio.h>
#include <string.h>

/* ===================== Bảng màu ===================== */
#define BG       RGB(10, 16, 30)      /* nền */
#define CARD     RGB(30, 40, 62)      /* nền thẻ */
#define CARD2    RGB(48, 60, 90)      /* nền thanh mức, vòng biểu tượng */
#define HEAD     RGB(0, 105, 92)      /* thanh tiêu đề */
#define MUTED    RGB(150, 160, 185)   /* chữ phụ */
#define DARK     RGB(12, 16, 26)      /* chữ trên nền sáng */
#define C_SOIL   RGB(120, 215, 80)    /* độ ẩm đất: xanh lá */
#define C_TEMP   RGB(255, 140, 50)    /* nhiệt độ: cam */
#define C_HUM    RGB(70, 170, 255)    /* độ ẩm không khí: xanh dương */
#define C_DAY    RGB(255, 205, 50)    /* ban ngày: vàng */
#define C_NIGHT  RGB(160, 130, 255)   /* ban đêm: tím */
#define C_RUN    RGB(40, 200, 110)    /* RUN */
#define C_STOP   RGB(235, 80, 70)     /* STOP, lỗi */
#define C_PUMP   RGB(40, 150, 255)    /* relay bơm */
#define C_FAN    RGB(0, 205, 205)     /* relay quạt */
#define C_LAMP   RGB(255, 190, 40)    /* relay đèn */

static const gfx_t *gfx;
static app_state_t *st;

static int drawn_screen = -1;   /* màn hình đang hiển thị; khác screen -> vẽ lại toàn bộ */

/* Giá trị đã vẽ lần trước. -999 = chưa vẽ, buộc vẽ lại */
static int last_soil, last_temp, last_hum, last_light, last_run;
static int last_pump, last_fan, last_lamp;
static int last_soil_on, last_fan_on;   /* ngưỡng đổi (lệnh UART) thì màu số cũng phải vẽ lại */
static int last_item, last_value, last_field, last_clock;

/* ===================== Hàm vẽ dùng chung ===================== */

static void text_center(int cx, int y, const char *s, uint16_t fg, uint16_t bg, int size)
{
    gfx_text(gfx, cx - (int)strlen(s) * 3 * size, y, s, fg, bg, size);
}

/* Thanh tiêu đề: logo + tên màn hình + dải 4 màu bên dưới */
static void draw_header(const char *title)
{
    gfx_fill(gfx, 0, 0, 320, 34, HEAD);
    gfx_fill(gfx, 0,   34, 80, 3, C_SOIL);
    gfx_fill(gfx, 80,  34, 80, 3, C_TEMP);
    gfx_fill(gfx, 160, 34, 80, 3, C_HUM);
    gfx_fill(gfx, 240, 34, 80, 3, C_DAY);
    gfx_circle(gfx, 18, 17, 12, C_SOIL);             /* logo: cây non trong vòng tròn xanh */
    gfx_fill(gfx, 17, 13, 3, 11, WHITE);
    gfx_circle(gfx, 13, 13, 3, WHITE);
    gfx_circle(gfx, 23, 11, 3, WHITE);
    gfx_text(gfx, 36, 10, title, WHITE, HEAD, 2);
}

/* Dòng hướng dẫn phím ở đáy màn hình */
static void draw_footer(const char *hint)
{
    gfx_fill(gfx, 0, 226, 320, 14, CARD);
    text_center(160, 229, hint, MUTED, CARD, 1);
}

/* Viên thuốc (pill) bo tròn có chữ ở giữa */
static void draw_pill(int x, int y, int w, int h, const char *s, uint16_t fg, uint16_t bg, int size)
{
    gfx_round(gfx, x, y, w, h, h / 2, bg);
    text_center(x + w / 2, y + (h - 8 * size) / 2, s, fg, bg, size);
}

/* Thanh mức: phần đã đầy màu 'color', phần còn lại màu CARD2 */
static void draw_bar(int x, int y, int w, int h, int value, int max, uint16_t color)
{
    if (value < 0)   value = 0;
    if (value > max) value = max;
    int full = w * value / max;
    gfx_fill(gfx, x, y, full, h, color);
    gfx_fill(gfx, x + full, y, w - full, h, CARD2);
}

/* Dấu độ (°) nhỏ */
static void draw_degree(int x, int y, uint16_t fg, uint16_t bg)
{
    gfx_circle(gfx, x, y, 3, fg);
    gfx_circle(gfx, x, y, 1, bg);
}

/* ===================== Biểu tượng (vẽ bằng hình tròn và chữ nhật) ===================== */

static void icon_sprout(int cx, int cy, uint16_t c)     /* cây non: độ ẩm đất */
{
    gfx_fill(gfx, cx - 1, cy - 3, 3, 10, c);
    gfx_circle(gfx, cx - 5, cy - 4, 4, c);
    gfx_circle(gfx, cx + 5, cy - 6, 4, c);
    gfx_fill(gfx, cx - 8, cy + 7, 17, 3, c);
}

static void icon_thermo(int cx, int cy, uint16_t c)     /* nhiệt kế */
{
    gfx_round(gfx, cx - 3, cy - 11, 7, 15, 3, c);
    gfx_circle(gfx, cx, cy + 5, 5, c);
    gfx_circle(gfx, cx, cy + 5, 2, WHITE);
}

static void icon_drop(int cx, int cy, uint16_t c)       /* giọt nước: độ ẩm không khí */
{
    for (int i = 0; i < 9; i++) {
        int hw = i * 6 / 9;
        gfx_fill(gfx, cx - hw, cy - 10 + i, 2 * hw + 1, 1, c);
    }
    gfx_circle(gfx, cx, cy + 3, 6, c);
    gfx_circle(gfx, cx - 2, cy + 3, 2, WHITE);
}

static void icon_sun(int cx, int cy, uint16_t c)        /* mặt trời */
{
    gfx_circle(gfx, cx, cy, 5, c);
    gfx_fill(gfx, cx - 1, cy - 11, 3, 4, c);  gfx_fill(gfx, cx - 1, cy + 8, 3, 4, c);
    gfx_fill(gfx, cx - 11, cy - 1, 4, 3, c);  gfx_fill(gfx, cx + 8, cy - 1, 4, 3, c);
    gfx_fill(gfx, cx - 8, cy - 8, 3, 3, c);   gfx_fill(gfx, cx + 6, cy - 8, 3, 3, c);
    gfx_fill(gfx, cx - 8, cy + 6, 3, 3, c);   gfx_fill(gfx, cx + 6, cy + 6, 3, 3, c);
}

static void icon_moon(int cx, int cy, uint16_t c, uint16_t bg)   /* mặt trăng khuyết */
{
    gfx_circle(gfx, cx, cy, 9, c);
    gfx_circle(gfx, cx + 5, cy - 4, 8, bg);
}

static void icon_clock(int cx, int cy, uint16_t c, uint16_t bg)  /* đồng hồ */
{
    gfx_circle(gfx, cx, cy, 11, c);
    gfx_circle(gfx, cx, cy, 8, bg);
    gfx_fill(gfx, cx - 1, cy - 6, 2, 7, c);
    gfx_fill(gfx, cx, cy - 1, 6, 2, c);
}

/* ===================== MÀN HÌNH CHÍNH ===================== */

/* Vị trí 4 thẻ cảm biến (lưới 2 x 2) */
#define CARD_W  148
#define CARD_H  62
static const int card_x[4] = { 8, 164, 8, 164 };
static const int card_y[4] = { 44, 44, 112, 112 };

static void draw_card_frame(int i, uint16_t accent, const char *label)
{
    int x = card_x[i], y = card_y[i];
    gfx_round(gfx, x, y, CARD_W, CARD_H, 8, CARD);
    gfx_fill(gfx, x, y + 12, 3, CARD_H - 24, accent);      /* vạch màu bên trái */
    gfx_circle(gfx, x + 24, y + 31, 16, CARD2);           /* vòng nền biểu tượng */
    gfx_text(gfx, x + 48, y + 8, label, MUTED, CARD, 1);
}

/* Vẽ lại vùng giá trị của thẻ i: xoá rồi viết chữ cỡ 3 */
static void card_value(int i, const char *s, uint16_t color, int size)
{
    int x = card_x[i] + 48, y = card_y[i] + 20;
    gfx_fill(gfx, x, y, 96, 26, CARD);
    gfx_text(gfx, x, y + (24 - 8 * size) / 2 + 1, s, color, CARD, size);
}

static void card_bar(int i, int value, int max, uint16_t color)
{
    draw_bar(card_x[i] + 48, card_y[i] + 50, 90, 5, value, max, color);
}

/* Ô trạng thái relay ở hàng dưới */
static void draw_relay(int x, const char *name, bool on, uint16_t color)
{
    uint16_t bg = on ? color : CARD;
    gfx_round(gfx, x, 182, 96, 38, 12, bg);
    gfx_circle(gfx, x + 18, 201, 8, on ? WHITE : CARD2);   /* đèn báo */
    if (on) gfx_circle(gfx, x + 18, 201, 4, color);
    gfx_text(gfx, x + 34, 187, name, on ? DARK : WHITE, bg, 2);
    gfx_text(gfx, x + 34, 207, on ? "DANG BAT" : "TAT", on ? DARK : MUTED, bg, 1);
}

static void draw_main(bool first)
{
    char s[24];

    if (first) {
        gfx_fill(gfx, 0, 0, 320, 240, BG);
        draw_header("SMART GARDEN");
        draw_card_frame(0, C_SOIL, "DO AM DAT");
        draw_card_frame(1, C_TEMP, "NHIET DO");
        draw_card_frame(2, C_HUM,  "DO AM KHONG KHI");
        draw_card_frame(3, C_DAY,  "ANH SANG");
        icon_sprout(card_x[0] + 24, card_y[0] + 31, C_SOIL);
        icon_thermo(card_x[1] + 24, card_y[1] + 31, C_TEMP);
        icon_drop(card_x[2] + 24, card_y[2] + 31, C_HUM);
        draw_footer("UP:Chay/Dung   SET:Cai dat   NEXT:Dong ho");
        last_soil = last_temp = last_hum = last_light = last_run = -999;
        last_pump = last_fan = last_lamp = -999;
    }

    /* Giờ và ngày trên thanh tiêu đề (vẽ mỗi lần, nhỏ nên nhanh) */
    sprintf(s, "%02d:%02d:%02d", st->now.hour, st->now.min, st->now.sec);
    gfx_text(gfx, 190, 7, s, WHITE, HEAD, 1);
    sprintf(s, "%02d/%02d/20%02d", st->now.day, st->now.month, st->now.year);
    gfx_text(gfx, 184, 20, s, RGB(170, 230, 220), HEAD, 1);

    /* Nhãn RUN / STOP */
    if (last_run != st->running) {
        last_run = st->running;
        gfx_fill(gfx, 244, 5, 70, 25, HEAD);
        if (st->running) draw_pill(246, 7, 66, 21, "RUN",  DARK,  C_RUN,  2);
        else         draw_pill(246, 7, 66, 21, "STOP", WHITE, C_STOP, 2);
    }

    if (st->soil_on != last_soil_on) { last_soil_on = st->soil_on;  last_soil = -999; }
    if (st->fan_on  != last_fan_on)  { last_fan_on  = st->fan_on;   last_temp = -999; }

    /* Thẻ độ ẩm đất */
    int v = st->have_data ? st->soil : -1;
    if (v != last_soil) {
        last_soil = v;
        if (v < 0) { card_value(0, "--", MUTED, 3); card_bar(0, 0, 100, C_SOIL); }
        else {
            sprintf(s, "%d%%", st->soil);
            card_value(0, s, st->soil < st->soil_on ? C_STOP : WHITE, 3);   /* khô hơn ngưỡng: chữ đỏ */
            card_bar(0, st->soil, 100, C_SOIL);
        }
    }

    /* Thẻ nhiệt độ và độ ẩm không khí (-1: chưa đo, -2: lỗi cảm biến) */
    v = !st->have_data ? -1 : (!st->dht_ok ? -2 : st->temp);
    if (v != last_temp) {
        last_temp = v;
        if (v == -1)      { card_value(1, "--", MUTED, 3);     card_bar(1, 0, 50, C_TEMP); }
        else if (v == -2) { card_value(1, "LOI CB", C_STOP, 2); card_bar(1, 0, 50, C_TEMP); }
        else {
            sprintf(s, "%d", st->temp);
            card_value(1, s, st->temp > st->fan_on ? C_TEMP : WHITE, 3);
            int x = card_x[1] + 48 + (int)strlen(s) * 18;
            draw_degree(x + 5, card_y[1] + 25, MUTED, CARD);
            gfx_text(gfx, x + 11, card_y[1] + 21, "C", MUTED, CARD, 3);
            card_bar(1, st->temp, 50, C_TEMP);
        }
    }
    v = !st->have_data ? -1 : (!st->dht_ok ? -2 : st->hum);
    if (v != last_hum) {
        last_hum = v;
        if (v == -1)      { card_value(2, "--", MUTED, 3);     card_bar(2, 0, 100, C_HUM); }
        else if (v == -2) { card_value(2, "LOI CB", C_STOP, 2); card_bar(2, 0, 100, C_HUM); }
        else { sprintf(s, "%d%%", st->hum); card_value(2, s, WHITE, 3); card_bar(2, st->hum, 100, C_HUM); }
    }

    /* Thẻ ánh sáng: đổi cả biểu tượng và màu */
    v = st->have_data ? st->is_day : -1;
    if (v != last_light) {
        last_light = v;
        int x = card_x[3], y = card_y[3];
        uint16_t c = (v == 0) ? C_NIGHT : C_DAY;
        gfx_fill(gfx, x, y + 12, 3, CARD_H - 24, c);
        gfx_circle(gfx, x + 24, y + 31, 16, CARD2);
        if (v == 0) icon_moon(x + 22, y + 31, c, CARD2);
        else        icon_sun(x + 24, y + 31, c);
        card_value(3, v < 0 ? "--" : (v ? "NGAY" : "DEM"), v < 0 ? MUTED : c, 3);
        gfx_fill(gfx, x + 48, y + 48, 96, 9, CARD);
        if (v >= 0) gfx_text(gfx, x + 48, y + 49, v ? "Troi sang" : "Troi toi", MUTED, CARD, 1);
    }

    /* 3 ô relay */
    if (last_pump != st->pump)  { last_pump = st->pump;  draw_relay(8,   "BOM",  st->pump,  C_PUMP); }
    if (last_fan  != st->fan)   { last_fan  = st->fan;   draw_relay(112, "QUAT", st->fan,   C_FAN);  }
    if (last_lamp != st->light) { last_lamp = st->light; draw_relay(216, "DEN",  st->light, C_LAMP); }
}

/* ===================== MÀN HÌNH CÀI ĐẶT ===================== */

static const char *set_tab[3]   = { "DO AM DAT", "NHIET DO", "TUOI NUOC" };
static const char *set_title[3] = { "Nguong do am dat", "Nguong nhiet do", "Thoi gian tuoi" };
static const char *set_note[3]  = { "Bom bat khi dat kho hon", "Quat bat khi nong hon", "Tuoi toi da moi lan" };
static const int   set_min[3]   = { 10, 15, 1 };
static const int   set_max[3]   = { 90, 45, 120 };
static const uint16_t set_color[3] = { C_SOIL, C_TEMP, C_PUMP };

static int setting_value(void)
{
    if (st->item == 0) return st->edit_soil;
    if (st->item == 1) return st->edit_fan;
    return st->edit_water;
}

/* Chỉ vẽ lại số lớn và thanh trượt (khi giữ UP/DOWN) */
static void draw_setting_value(void)
{
    char s[24];
    int v = setting_value();
    uint16_t c = set_color[st->item];

    gfx_fill(gfx, 84, 136, 152, 36, CARD);
    if (st->item == 0) sprintf(s, "%d%%", v);
    if (st->item == 1) sprintf(s, "%dC", v);
    if (st->item == 2) sprintf(s, "%ds", v);
    text_center(160, 138, s, WHITE, CARD, 4);

    /* thanh trượt: phần đã chọn có màu, nút tròn trắng */
    int x0 = 40, w = 240;
    int pos = x0 + w * (v - set_min[st->item]) / (set_max[st->item] - set_min[st->item]);
    gfx_fill(gfx, 28, 180, 264, 18, CARD);
    gfx_fill(gfx, x0, 187, pos - x0, 5, c);
    gfx_fill(gfx, pos, 187, x0 + w - pos, 5, CARD2);
    gfx_circle(gfx, pos, 189, 8, WHITE);
    gfx_circle(gfx, pos, 189, 4, c);
}

static void draw_settings(bool first)
{
    char s[24];

    if (first) {
        gfx_fill(gfx, 0, 0, 320, 240, BG);
        draw_header("CAI DAT");
        draw_footer("UP/DOWN:Chinh   NEXT:Muc ke   SET:Luu");
        last_item = last_value = -999;
    }

    if (st->item != last_item) {             /* đổi mục: vẽ lại thẻ */
        last_item  = st->item;
        last_value = -999;
        uint16_t c = set_color[st->item];

        sprintf(s, "%d/3", st->item + 1);
        draw_pill(254, 7, 58, 21, s, WHITE, CARD2, 2);

        for (int i = 0; i < 3; i++) {    /* 3 tab ở trên */
            bool sel = (i == st->item);
            draw_pill(8 + i * 104, 44, 96, 22, set_tab[i], sel ? DARK : MUTED,
                      sel ? set_color[i] : CARD, 1);
        }

        gfx_round(gfx, 8, 72, 304, 148, 10, CARD);
        gfx_circle(gfx, 40, 104, 22, CARD2);
        if (st->item == 0) icon_sprout(40, 104, c);
        if (st->item == 1) icon_thermo(40, 104, c);
        if (st->item == 2) icon_drop(40, 104, c);
        gfx_text(gfx, 74, 88, set_title[st->item], WHITE, CARD, 2);
        gfx_text(gfx, 74, 110, set_note[st->item], MUTED, CARD, 1);

        gfx_circle(gfx, 52, 154, 16, CARD2);  /* nút - và + */
        text_center(52, 147, "-", WHITE, CARD2, 2);
        gfx_circle(gfx, 268, 154, 16, CARD2);
        text_center(268, 147, "+", WHITE, CARD2, 2);

        sprintf(s, "%d", set_min[st->item]);
        gfx_text(gfx, 28, 205, s, MUTED, CARD, 1);
        sprintf(s, "%d", set_max[st->item]);
        gfx_text(gfx, 292 - (int)strlen(s) * 6, 205, s, MUTED, CARD, 1);
    }

    if (setting_value() != last_value) {
        last_value = setting_value();
        draw_setting_value();
    }
}

/* ===================== MÀN HÌNH CHỈNH ĐỒNG HỒ ===================== */

static const char *clock_name[5] = { "GIO", "PHUT", "NGAY", "THANG", "NAM" };

/* Một ô số: ô đang chỉnh nền vàng chữ tối, ô khác nền thẻ chữ trắng */
static void clock_box(int x, int y, int w, int h, const char *s, bool sel, int size)
{
    uint16_t bg = sel ? C_DAY : CARD;
    gfx_round(gfx, x, y, w, h, 8, bg);
    text_center(x + w / 2, y + (h - 8 * size) / 2, s, sel ? DARK : WHITE, bg, size);
}

static void draw_clock(bool first)
{
    char s[24];

    if (first) {
        gfx_fill(gfx, 0, 0, 320, 240, BG);
        draw_header("CHINH GIO");
        draw_footer("UP/DOWN:Chinh   NEXT:Truong ke   SET:Luu");
        icon_clock(232, 17, WHITE, HEAD);
        text_center(108, 48, "GIO", MUTED, BG, 1);
        text_center(212, 48, "PHUT", MUTED, BG, 1);
        gfx_circle(gfx, 160, 78, 4, WHITE);   /* dấu hai chấm */
        gfx_circle(gfx, 160, 98, 4, WHITE);
        text_center(76, 126, "NGAY", MUTED, BG, 1);
        text_center(158, 126, "THANG", MUTED, BG, 1);
        text_center(256, 126, "NAM", MUTED, BG, 1);
        text_center(121, 146, "/", MUTED, BG, 3);
        text_center(203, 146, "/", MUTED, BG, 3);
        last_field = last_clock = -999;
    }

    /* Gộp tất cả giá trị thành 1 số để biết có gì thay đổi không */
    int key = (((st->edit_h * 60 + st->edit_m) * 32 + st->edit_d) * 13 + st->edit_mo) * 100 + st->edit_y;
    if (key == last_clock && st->field == last_field) return;
    last_clock = key;
    last_field = st->field;

    sprintf(s, "%d/5", st->field + 1);
    draw_pill(254, 7, 58, 21, s, WHITE, CARD2, 2);

    sprintf(s, "%02d", st->edit_h);   clock_box(72, 60, 72, 56, s, st->field == 0, 4);
    sprintf(s, "%02d", st->edit_m);   clock_box(176, 60, 72, 56, s, st->field == 1, 4);
    sprintf(s, "%02d", st->edit_d);   clock_box(48, 136, 56, 42, s, st->field == 2, 3);
    sprintf(s, "%02d", st->edit_mo);  clock_box(130, 136, 56, 42, s, st->field == 3, 3);
    sprintf(s, "20%02d", st->edit_y); clock_box(212, 136, 88, 42, s, st->field == 4, 3);

    gfx_fill(gfx, 0, 192, 320, 24, BG);
    sprintf(s, "Dang chinh: %s", clock_name[st->field]);
    text_center(160, 196, s, C_DAY, BG, 2);
}

/* ===================== Gọi từ app_garden ===================== */

/* Gọi mỗi 500 ms, và ngay sau khi nhấn phím */
void app_display_update(const gfx_t *lcd, app_state_t *state)
{
    gfx = lcd;
    st = state;

    bool first = (st->screen != drawn_screen);
    drawn_screen = st->screen;

    bsp_rtc_read(&st->now);
    if (st->screen == SCR_MAIN)     draw_main(first);
    if (st->screen == SCR_SETTINGS) draw_settings(first);
    if (st->screen == SCR_CLOCK)    draw_clock(first);
}
