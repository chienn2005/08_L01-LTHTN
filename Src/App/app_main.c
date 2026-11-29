/* Portable entry point: talks only to bsp.h / middleware, no stm32 headers.
   Task_Sensors will replace this loop later. */
#include "app_main.h"
#include "bsp.h"
#include "delay_us.h"
#include "error_codes.h"
#include "app_log.h"
#include "app_test.h"
#include "app_relay_test.h"
#include "app_garden.h"

/* 0 = normal loop below, 1 = console bring-up test (app_test.c), 2 = button -> relay test (app_relay_test.c), 3 = all relays toggle every 1 s,
   4 = LCD user interface (app_garden.c) */
#ifndef APP_TEST
#define APP_TEST 4
#endif

volatile uint8_t  g_soil_pct, g_dark, g_hum_pct;
volatile int16_t  g_temp_x10;

void app_main(void)
{
    if (APP_TEST == 1) app_test();        /* never returns */
    if (APP_TEST == 2) app_relay_test();  /* never returns */
    bsp_init();
    if (APP_TEST == 4) {
        app_garden_init();
        for (;;) app_garden_step();
    }
    for (bool on = true; APP_TEST == 3; on = !on) {
        for (int i = 0; i < BSP_RELAY_COUNT; i++) bsp_relay_set((bsp_relay_t)i, on);
        delay_us(1000000);
    }
    for (;;) {
        delay_us(2000000);                /* 2 s sample period (DHT11). shortcut: blocking wait, becomes vTaskDelay in Task_Sensors */
        g_soil_pct = bsp_soil_percent();
        g_dark     = bsp_is_dark();
        int16_t t;
        uint8_t h;
        bool air_ok = bsp_air_read(&t, &h) == ERROR_OK;
        if (air_ok) { g_temp_x10 = t; g_hum_pct = h; }
        app_log_data(bsp_millis(), g_soil_pct, g_dark, air_ok, g_temp_x10, g_hum_pct);
    }
}
