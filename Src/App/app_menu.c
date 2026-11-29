/* app_menu.c - Xử lý menu bằng 4 phím UP, DOWN, SET, NEXT */
#include "app_menu.h"
#include "button.h"
#include "app_log.h"
#include "bsp.h"
#include "bsp_ui.h"

/* Gọi mỗi 10 ms. Trả về số phím vừa nhấn (BSP_BTN_*), hoặc -1 nếu không có */
static int read_button(bool *repeat)          /* *repeat: sự kiện do giữ phím (tự lặp) */
{
    static button_t btn[BSP_BTN_COUNT];
    int pressed = -1;
    *repeat = false;

    for (int i = 0; i < BSP_BTN_COUNT; i++) {
        button_event_t e = button_scan(&btn[i], bsp_button_pressed((bsp_button_t)i),
                                       i == BSP_BTN_UP || i == BSP_BTN_DOWN);
        if (e != BUTTON_NONE) pressed = i;
        if (e == BUTTON_REPEAT) *repeat = true;
    }
    return pressed;
}

static int limit(int v, int lo, int hi)     /* giới hạn trong [lo, hi] */
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int wrap(int v, int lo, int hi)      /* vượt quá thì quay vòng */
{
    if (v < lo) return hi;
    if (v > hi) return lo;
    return v;
}

/* Gọi mỗi 10 ms. Trả về true nếu có phím được xử lý (để vẽ lại màn hình ngay) */
bool app_menu_scan(app_state_t *st)
{
    bool btn_repeat;
    int b = read_button(&btn_repeat);
    if (b < 0) return false;

    int dir = (b == BSP_BTN_UP) ? 1 : (b == BSP_BTN_DOWN) ? -1 : 0;   /* +1 / -1 khi chỉnh giá trị */

    if (st->screen == SCR_MAIN) {
        if (btn_repeat) return false;           /* màn hình chính không dùng giữ phím */
        if (b == BSP_BTN_UP) {                      /* Chạy / Dừng */
            st->running = !st->running;
            bsp_rtc_read(&st->now);
            app_log_start_stop(st->running, &st->now);
        } else if (b == BSP_BTN_SET) {              /* vào cài đặt */
            st->edit_soil = st->soil_on;  st->edit_fan = st->fan_on;  st->edit_water = st->water_s;
            st->item = 0;
            st->screen = SCR_SETTINGS;
        } else if (b == BSP_BTN_NEXT) {             /* vào chỉnh đồng hồ */
            bsp_rtc_read(&st->now);
            st->edit_h = st->now.hour;  st->edit_m  = st->now.min;
            st->edit_d = st->now.day;   st->edit_mo = st->now.month;  st->edit_y = st->now.year;
            st->field = 0;
            st->screen = SCR_CLOCK;
        }
    } else if (st->screen == SCR_SETTINGS) {
        if (dir != 0) {
            if (st->item == 0) st->edit_soil  = limit(st->edit_soil  + dir, 10, 90);
            if (st->item == 1) st->edit_fan   = limit(st->edit_fan   + dir, 15, 45);
            if (st->item == 2) st->edit_water = limit(st->edit_water + dir, 1, 120);
        } else if (b == BSP_BTN_NEXT) {
            st->item = (st->item + 1) % 3;
        } else if (b == BSP_BTN_SET) {              /* lưu và quay về */
            st->soil_on = st->edit_soil;  st->fan_on = st->edit_fan;  st->water_s = st->edit_water;
            st->screen = SCR_MAIN;
        }
    } else {                                    /* SCR_CLOCK */
        if (dir != 0) {
            if (st->field == 0) st->edit_h  = wrap(st->edit_h  + dir, 0, 23);
            if (st->field == 1) st->edit_m  = wrap(st->edit_m  + dir, 0, 59);
            if (st->field == 2) st->edit_d  = wrap(st->edit_d  + dir, 1, 31);
            if (st->field == 3) st->edit_mo = wrap(st->edit_mo + dir, 1, 12);
            if (st->field == 4) st->edit_y  = wrap(st->edit_y  + dir, 24, 99);
        } else if (b == BSP_BTN_NEXT) {
            st->field = (st->field + 1) % 5;
        } else if (b == BSP_BTN_SET) {
            rtc_datetime_t t = { .hour = st->edit_h, .min = st->edit_m, .sec = 0,
                                 .day = st->edit_d, .month = st->edit_mo, .year = st->edit_y };
            bsp_rtc_write(&t);
            st->screen = SCR_MAIN;
        }
    }
    return true;
}
