/* Vòng lặp giao diện: mỗi việc chạy theo chu kỳ riêng.
 * Chưa có điều khiển relay tự động. */
#include "app_garden.h"
#include "app_menu.h"
#include "app_display.h"
#include "app_log.h"
#include "bsp.h"
#include "bsp_ui.h"
#include "error_codes.h"

static app_state_t st = APP_STATE_DEFAULT;
static const gfx_t *lcd;
static uint32_t t_button, t_sensor, t_display;
static uint8_t  air_fails;

static void read_sensors(void)
{
    st.soil   = bsp_soil_percent();
    st.is_day = !bsp_is_dark();
    int16_t t = 0;
    uint8_t h = 0;
    bool air_ok = bsp_air_read(&t, &h) == ERROR_OK;
    if (air_ok) {
        st.temp = t / 10;  st.hum = h;
        st.dht_ok = true;  air_fails = 0;
    } else if (air_fails < 3 && ++air_fails == 3) {
        st.dht_ok = false;                       /* lỗi 3 lần liên tiếp */
    }
    st.have_data = true;
    if (st.running) app_log_data(bsp_millis(), st.soil, !st.is_day, air_ok, t, h);
}

void app_garden_init(void)
{
    bsp_ui_init();
    lcd = bsp_lcd();
    app_display_update(lcd, &st);
}

void app_garden_step(void)
{
    uint32_t now = bsp_millis();

    if (now - t_button >= 10) {                  /* quét phím mỗi 10 ms */
        t_button = now;
        if (app_menu_scan(&st)) app_display_update(lcd, &st);  /* có phím -> vẽ lại ngay */
    }
    if (now - t_sensor >= 2000) {                /* đọc cảm biến mỗi 2 s (DHT11 tối đa 1 lần/giây) */
        t_sensor = now;
        read_sensors();
    }
    if (now - t_display >= 500) {                /* vẽ màn hình mỗi 0.5 s */
        t_display = now;
        app_display_update(lcd, &st);
    }
}

const app_state_t *app_garden_state(void) { return &st; }
