/* Host test of the garden UI loop (timing, buttons, menu, DHT11 error rule) with a fake BSP.
 * gcc -Wall -ISrc/App -ISrc/BSP -ISrc/MiddleWare/Gfx -ISrc/MiddleWare/Button -ISrc/MiddleWare/Scheduler -ISrc/MiddleWare/Common -ISrc/MiddleWare/Console -ISrc/Driver/Components/rtc Tests/test_garden.c Src/App/app_garden.c Src/App/app_cmd.c Src/App/app_menu.c Src/App/app_display.c Src/MiddleWare/Gfx/gfx.c Src/MiddleWare/Button/button.c Src/MiddleWare/Scheduler/scheduler.c Src/App/app_log.c Src/MiddleWare/Console/console.c -o /tmp/t && /tmp/t */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_garden.h"
#include "bsp.h"
#include "bsp_ui.h"
#include "error_codes.h"
#include "scheduler.h"

static uint32_t ms;
static bool btn[BSP_BTN_COUNT], air_ok;
static rtc_datetime_t rtc = { .hour = 8, .min = 30, .sec = 12, .day = 29, .month = 11, .year = 26 };

static int soil_draws, temp_draws;              /* số lần vẽ lại vùng giá trị của thẻ đất, thẻ nhiệt độ */
static void window(void *c, int x0, int y0, int x1, int y1)
{
    assert(x0 >= 0 && y0 >= 0 && x1 < 320 && y1 < 240);
    if (x0 == 56  && y0 == 64) soil_draws++;
    if (x0 == 212 && y0 == 64) temp_draws++;
}
static void pixels(void *c, const uint8_t *d, uint16_t n) {}
static const gfx_t lcd = { 0, window, pixels };

static char uart[4096]; static size_t sent;
uint32_t console_putchar(char c) { assert(sent < sizeof uart - 1); uart[sent++] = c; return ERROR_OK; }
static void uart_clear(void) { memset(uart, 0, sizeof uart); sent = 0; }
static const char *rx = "";
uint32_t console_getchar(char *c) { if (!*rx) return ERROR_OK + 1; *c = *rx++; return ERROR_OK; }
static bool relay[BSP_RELAY_COUNT];
static uint8_t soil = 45;
void bsp_relay_set(bsp_relay_t id, bool on) { relay[id] = on; }
bool bsp_relay_is_on(bsp_relay_t id) { return relay[id]; }

void bsp_ui_init(void) {}
const gfx_t *bsp_lcd(void) { return &lcd; }
void bsp_rtc_read(rtc_datetime_t *t) { *t = rtc; }
void bsp_rtc_write(const rtc_datetime_t *t) { rtc = *t; }
uint32_t bsp_millis(void) { return ms; }
bool bsp_button_pressed(bsp_button_t id) { return btn[id]; }
uint8_t bsp_soil_percent(void) { return soil; }
bool bsp_is_dark(void) { return true; }
uint32_t bsp_air_read(int16_t *t, uint8_t *h) { if (!air_ok) return ERROR_OK + 1; *t = 285; *h = 70; return ERROR_OK; }

static void run(uint32_t dur) { while (dur--) { ms++; SchedulerSysTickIntHandler(); app_garden_step(); } }
static void cmd(const char *line) { uart_clear(); rx = line; run(50); assert(!*rx); }
static void hold(bsp_button_t b, uint32_t dur) { btn[b] = true; run(dur); btn[b] = false; run(50); }

static void count_call(void *p) { ++*(int *)p; }

static void test_scheduler(void)
{
    int on = 0, off = 0;
    tSchedulerTask t[] = { { count_call, &on, 10, UINT32_MAX - 4, true }, { count_call, &off, 10, 0, false } };
    SchedulerRun(t, 2, 4);  assert(on == 0);              /* 9 tick qua điểm tràn: chưa đến hạn */
    SchedulerRun(t, 2, 5);  assert(on == 1 && off == 0);  /* đủ 10 tick; task tắt không chạy */
    SchedulerRun(t, 2, 5);  assert(on == 1);              /* không gọi lặp trong cùng tick */
}

int main(void)
{
    test_scheduler();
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
    uart_clear(); run(5000);                         /* log mỗi 5 s */
    assert(strncmp(uart, "DATA,", 5) == 0 && strstr(uart + 5, "DATA,") == 0);
    assert(strstr(uart, ",45,1,28.5,0,0,1,70\r\n"));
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

    /* điều khiển tự động: STOP thì mọi relay tắt */
    soil = 20;
    run(20000); assert(!relay[BSP_RELAY_PUMP] && !relay[BSP_RELAY_FAN] && !relay[BSP_RELAY_LIGHT]);

    rtc.hour = 8;
    hold(BSP_BTN_UP, 50); assert(s->running);
    run(10000);
    assert(relay[BSP_RELAY_LIGHT] && s->light);        /* 8h, trời tối */
    assert(!relay[BSP_RELAY_FAN]);                     /* 28 < 30 */

    while (relay[BSP_RELAY_PUMP]) run(1);              /* bỏ qua lần tưới đang dở */
    while (!relay[BSP_RELAY_PUMP]) run(1);             /* đất khô: bơm bật */
    uint32_t t0 = ms;
    while (relay[BSP_RELAY_PUMP]) run(1);
    assert(ms - t0 == (uint32_t)s->water_s * 1000);    /* tắt khi hết thời gian tưới */
    t0 = ms;
    while (!relay[BSP_RELAY_PUMP]) run(1);
    assert(ms - t0 == 60000);                          /* nghỉ đủ rồi mới tưới lại */
    soil = 80;
    run(3000); assert(!relay[BSP_RELAY_PUMP]);         /* đủ ẩm: tắt sớm */

    rtc.hour = 18;
    run(10000); assert(!relay[BSP_RELAY_LIGHT]);       /* ngoài khung giờ ngày */
    rtc.hour = 8;
    run(10000); assert(relay[BSP_RELAY_LIGHT]);

    hold(BSP_BTN_SET, 50);                             /* hạ ngưỡng quạt xuống 28 */
    hold(BSP_BTN_NEXT, 50);
    hold(BSP_BTN_DOWN, 50); hold(BSP_BTN_DOWN, 50);
    hold(BSP_BTN_SET, 50); assert(s->fan_on == 28);
    run(10000); assert(!relay[BSP_RELAY_FAN]);         /* 28 = ngưỡng: chưa bật */
    hold(BSP_BTN_SET, 50); hold(BSP_BTN_NEXT, 50); hold(BSP_BTN_DOWN, 50); hold(BSP_BTN_SET, 50);
    run(10000); assert(relay[BSP_RELAY_FAN] && s->fan);  /* 28 > 27: bật */
    air_ok = false;
    run(20000); assert(!relay[BSP_RELAY_FAN]);         /* DHT11 lỗi: tắt quạt */

    hold(BSP_BTN_UP, 50); assert(!s->running);
    assert(!relay[BSP_RELAY_PUMP] && !relay[BSP_RELAY_FAN] && !relay[BSP_RELAY_LIGHT] && !s->light);

    /* lệnh UART */
    cmd("get\r\n");               assert(strstr(uart, "#soil_on=") && strstr(uart, "fan_on=27"));
    cmd("set soil 55\r\n");       assert(s->soil_on == 55 && strstr(uart, "#OK soil=55"));
    cmd("set soil 91\n");          assert(s->soil_on == 55 && strstr(uart, "#ERR"));
    cmd("set fan 3x\n");           assert(s->fan_on == 27 && strstr(uart, "#ERR"));
    cmd("set water\n");            assert(s->water_s == 10 && strstr(uart, "#help"));
    cmd("set water 5 aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n"); assert(s->water_s == 10 && strstr(uart, "qua dai"));
    cmd("set wa");                 assert(sent == 0);                 /* chưa hết dòng */
    cmd("ter 5\n");                assert(s->water_s == 5);
    cmd("pump maybe\n");           assert(!relay[BSP_RELAY_PUMP] && strstr(uart, "#help"));

    cmd("light on\n");             assert(relay[BSP_RELAY_LIGHT] && s->light);
    hold(BSP_BTN_SET, 50); hold(BSP_BTN_SET, 50);
    run(10000);                    assert(relay[BSP_RELAY_LIGHT]);    /* phím và task tự động không tắt relay bật tay */
    cmd("light off\n");            assert(!relay[BSP_RELAY_LIGHT]);
    cmd("pump on\n");              assert(relay[BSP_RELAY_PUMP]);
    run(4000);                     assert(relay[BSP_RELAY_PUMP]);
    run(2000);                     assert(!relay[BSP_RELAY_PUMP]);    /* tự tắt sau 5 s */
    cmd("fan on\n");               assert(relay[BSP_RELAY_FAN]);

    hold(BSP_BTN_UP, 50);          assert(s->running);
    cmd("light on\n");             assert(strstr(uart, "#ERR dang RUN"));
    hold(BSP_BTN_UP, 50);          assert(!s->running && !relay[BSP_RELAY_FAN]);

    /* đổi ngưỡng qua UART: thẻ được vẽ lại dù số đo không đổi */
    run(5000);
    int d_soil = soil_draws, d_temp = temp_draws;
    run(2000);                     assert(soil_draws == d_soil && temp_draws == d_temp);
    cmd("set soil 60\n");          run(500); assert(soil_draws > d_soil && temp_draws == d_temp);
    d_soil = soil_draws;
    cmd("set fan 35\n");           run(500); assert(temp_draws > d_temp && soil_draws == d_soil);

    /* đang mở menu cài đặt: từ chối set */
    hold(BSP_BTN_SET, 50);         assert(s->screen == SCR_SETTINGS);
    cmd("set soil 20\n");          assert(s->soil_on == 60 && strstr(uart, "#ERR dang mo menu"));
    hold(BSP_BTN_SET, 50);         assert(s->screen == SCR_MAIN && s->soil_on == 60);
    cmd("set soil 20\n");          assert(s->soil_on == 20);

    puts("garden: OK");
    return 0;
}
