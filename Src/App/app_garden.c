/* Vòng lặp giao diện: mỗi việc chạy theo chu kỳ riêng.
 * RUN: relay điều khiển tự động. STOP: điều khiển tay qua UART. */
#include "app_garden.h"
#include "app_menu.h"
#include "app_display.h"
#include "app_log.h"
#include "app_cmd.h"
#include "scheduler.h"
#include "bsp.h"
#include "bsp_ui.h"
#include "error_codes.h"

#define PUMP_REST_MS  60000u    /* nghỉ sau mỗi lần tưới để nước kịp thấm */
#define DAY_START_H   6         /* khung giờ ban ngày [6h, 18h) theo RTC */
#define DAY_END_H     18

static app_state_t st = APP_STATE_DEFAULT;
static const gfx_t *lcd;
static uint8_t  air_fails;
static bool     air_ok;          /* kết quả lần đọc DHT11 gần nhất */
static int16_t  temp_x10;
static uint32_t pump_t_on, pump_t_off;
static bool     pump_resting;

static void set_relay(bsp_relay_t id, bool *state, bool on)
{
    *state = on;
    bsp_relay_set(id, on);
}

static void pump_set(bool on)
{
    if (on && !st.pump) pump_t_on = bsp_millis();
    if (!on && st.pump) { pump_t_off = bsp_millis();  pump_resting = true; }
    set_relay(BSP_RELAY_PUMP, &st.pump, on);
}

static void all_off(void)
{
    pump_set(false);
    set_relay(BSP_RELAY_FAN,   &st.fan,   false);
    set_relay(BSP_RELAY_LIGHT, &st.light, false);
}

bool app_garden_manual(bsp_relay_t id, bool on)
{
    if (st.running) return false;
    if (id == BSP_RELAY_PUMP)  pump_set(on);
    if (id == BSP_RELAY_FAN)   set_relay(id, &st.fan,   on);
    if (id == BSP_RELAY_LIGHT) set_relay(id, &st.light, on);
    return true;
}

static void sensor_task(void *param)
{
    (void)param;
    st.soil   = bsp_soil_percent();
    st.is_day = !bsp_is_dark();
    int16_t t = 0;
    uint8_t h = 0;
    air_ok = bsp_air_read(&t, &h) == ERROR_OK;
    if (air_ok) {
        temp_x10 = t;
        st.temp = t / 10;  st.hum = h;
        st.dht_ok = true;  air_fails = 0;
    } else if (air_fails < 3 && ++air_fails == 3) {
        st.dht_ok = false;                       /* lỗi 3 lần liên tiếp */
    }
    st.have_data = true;
}

static void button_task(void *param)
{
    (void)param;
    bool was_running = st.running;
    if (!app_menu_scan(&st)) return;
    if (was_running && !st.running) all_off();  /* vừa STOP: tắt ngay */
    app_display_update(lcd, &st);               /* có phím -> vẽ lại ngay */
}

/* shortcut: bơm, quạt chưa có vùng trễ quanh ngưỡng; thêm nếu relay đóng ngắt liên tục */
static void pump_task(void *param)
{
    (void)param;
    uint32_t now = bsp_millis();
    bool timeout = now - pump_t_on >= (uint32_t)st.water_s * 1000u;

    if (pump_resting && now - pump_t_off >= PUMP_REST_MS) pump_resting = false;
    if (!st.running) {                          /* bật tay cũng bị giới hạn thời gian tưới */
        if (st.pump && timeout) pump_set(false);
        return;
    }
    if (!st.have_data) return;

    bool dry = st.soil < st.soil_on;
    if (!st.pump) {
        if (dry && !pump_resting) pump_set(true);
    } else if (!dry || timeout) {               /* đủ ẩm hoặc hết thời gian tưới */
        pump_set(false);
    }
}

static void fan_task(void *param)
{
    (void)param;
    if (st.running) set_relay(BSP_RELAY_FAN, &st.fan, st.dht_ok && st.temp > st.fan_on);
}

static void light_task(void *param)
{
    (void)param;
    if (!st.running) return;
    bsp_rtc_read(&st.now);
    bool daytime = st.now.hour >= DAY_START_H && st.now.hour < DAY_END_H;
    set_relay(BSP_RELAY_LIGHT, &st.light, st.have_data && daytime && !st.is_day);
}

static void cmd_task(void *param)
{
    (void)param;
    app_cmd_poll(&st);
}

static void log_task(void *param)
{
    (void)param;
    if (st.running && st.have_data)
        app_log_data(bsp_millis(), st.soil, !st.is_day, air_ok, temp_x10, st.hum);
}

static void lcd_task(void *param)
{
    (void)param;
    app_display_update(lcd, &st);
}

/* Bảng task, 1 tick = 1 ms. Thứ tự trong bảng là thứ tự chạy khi cùng đến hạn */
static tSchedulerTask g_psSchedulerTable[] = {
    /* hàm        tham số  chu kỳ  lần cuối  bật */
    { button_task, 0,         10,     0,     true },
    { sensor_task, 0,       2000,     0,     true },   /* DHT11 tối đa 1 lần/giây */
    { pump_task,   0,       1000,     0,     true },
    { fan_task,    0,       5000,     0,     true },
    { light_task,  0,       5000,     0,     true },
    { cmd_task,    0,         50,     0,     true },
    { log_task,    0,       5000,     0,     true },
    { lcd_task,    0,        500,     0,     true },
};
#define TASK_COUNT ((int)(sizeof g_psSchedulerTable / sizeof g_psSchedulerTable[0]))

void app_garden_init(void)
{
    bsp_ui_init();
    lcd = bsp_lcd();
    app_display_update(lcd, &st);
    SchedulerInit(1000);                       /* 1 tick = 1 ms */
}

void app_garden_step(void)
{
    SchedulerRun(g_psSchedulerTable, TASK_COUNT, SchedulerTickCountGet());
}

const app_state_t *app_garden_state(void) { return &st; }
