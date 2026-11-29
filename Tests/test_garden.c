/* Host test of the garden UI loop (timing, buttons, menu, DHT11 error rule) with a fake BSP.
 * gcc -Wall -ISrc/App -ISrc/BSP -ISrc/MiddleWare/Gfx -ISrc/MiddleWare/Button -ISrc/MiddleWare/Common -ISrc/MiddleWare/Console -ISrc/Driver/Components/rtc Tests/test_garden.c Src/App/app_garden.c Src/App/app_menu.c Src/App/app_display.c Src/MiddleWare/Gfx/gfx.c Src/MiddleWare/Button/button.c Src/App/app_log.c Src/MiddleWare/Console/console.c -o /tmp/t && /tmp/t */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_garden.h"
#include "bsp.h"
#include "bsp_ui.h"
#include "error_codes.h"

static uint32_t ms;
static bool btn[BSP_BTN_COUNT], air_ok;
static rtc_datetime_t rtc = { .hour = 8, .min = 30, .sec = 12, .day = 29, .month = 11, .year = 26 };

static void window(void *c, int x0, int y0, int x1, int y1) { assert(x0 >= 0 && y0 >= 0 && x1 < 320 && y1 < 240); }
static void pixels(void *c, const uint8_t *d, uint16_t n) {}
static const gfx_t lcd = { 0, window, pixels };

static char uart[4096]; static size_t sent;
uint32_t console_putchar(char c) { assert(sent < sizeof uart - 1); uart[sent++] = c; return ERROR_OK; }
static void uart_clear(void) { memset(uart, 0, sizeof uart); sent = 0; }
bool bsp_relay_is_on(bsp_relay_t id) { return false; }

void bsp_ui_init(void) {}
const gfx_t *bsp_lcd(void) { return &lcd; }
void bsp_rtc_read(rtc_datetime_t *t) { *t = rtc; }
void bsp_rtc_write(const rtc_datetime_t *t) { rtc = *t; }
uint32_t bsp_millis(void) { return ms; }
bool bsp_button_pressed(bsp_button_t id) { return btn[id]; }
uint8_t bsp_soil_percent(void) { return 45; }
bool bsp_is_dark(void) { return true; }
uint32_t bsp_air_read(int16_t *t, uint8_t *h) { if (!air_ok) return ERROR_OK + 1; *t = 285; *h = 70; return ERROR_OK; }

static void run(uint32_t dur) { while (dur--) { ms++; app_garden_step(); } }
static void hold(bsp_button_t b, uint32_t dur) { btn[b] = true; run(dur); btn[b] = false; run(50); }

int main(void)
{
    const app_state_t *s = app_garden_state();
    app_garden_init();
    assert(s->soil_on == 40 && s->fan_on == 30 && s->water_s == 10 && !s->have_data);

    air_ok = true;
    run(1999); assert(!s->have_data);
    run(1);    assert(s->have_data && s->dht_ok && s->soil == 45 && s->temp == 28 && s->hum == 70 && !s->is_day);

    air_ok = false;
    run(4000); assert(s->dht_ok);                    /* 2 failures: still ok */
    run(2000); assert(!s->dht_ok && s->temp == 28);  /* 3rd failure */
    air_ok = true;
    run(2000); assert(s->dht_ok);

    hold(BSP_BTN_UP, 20); assert(!s->running);       /* shorter than 30 ms: bounce */
    assert(sent == 0);                               /* nothing is sent while stopped */
    hold(BSP_BTN_UP, 50); assert(s->running);
    assert(strcmp(uart, "#START:29/11/2026 08:30:12\r\n") == 0);
    uart_clear(); run(2000);
    assert(strncmp(uart, "DATA,", 5) == 0 && strstr(uart, ",45,1,28.5,0,0,0,70\r\n"));
    uart_clear();
    hold(BSP_BTN_UP, 2000); assert(!s->running);     /* main screen ignores auto-repeat */
    assert(strstr(uart, "#STOP:29/11/2026 08:30:12\r\n"));

    hold(BSP_BTN_SET, 50);  assert(s->screen == SCR_SETTINGS);
    hold(BSP_BTN_UP, 50);   assert(s->edit_soil == 41 && s->soil_on == 40);
    hold(BSP_BTN_UP, 1500); assert(s->edit_soil > 43);          /* auto-repeat */
    int want = s->edit_soil;
    hold(BSP_BTN_SET, 50);  assert(s->screen == SCR_MAIN && s->soil_on == want);

    hold(BSP_BTN_NEXT, 50); assert(s->screen == SCR_CLOCK && s->edit_h == 8);
    hold(BSP_BTN_DOWN, 50);
    hold(BSP_BTN_SET, 50);
    assert(s->screen == SCR_MAIN && rtc.hour == 7 && rtc.min == 30 && rtc.sec == 0 && rtc.day == 29);

    puts("garden: OK");
    return 0;
}
