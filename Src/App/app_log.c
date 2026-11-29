#include "app_log.h"
#include "bsp.h"
#include "console.h"

void app_log_data(uint32_t ms, uint8_t soil_pct, bool dark, bool air_ok, int16_t temp_x10, uint8_t hum_pct)
{
    console_printf("DATA,%u,%d,%d,", ms, soil_pct, dark);
    if (air_ok) {
        int t = temp_x10 < 0 ? -temp_x10 : temp_x10;   /* sign apart: -5 must print as -0.5 */
        console_printf("%s%d.%d", temp_x10 < 0 ? "-" : "", t / 10, t % 10);
    }
    console_printf(",%d,%d,%d,", bsp_relay_is_on(BSP_RELAY_PUMP),
                   bsp_relay_is_on(BSP_RELAY_FAN), bsp_relay_is_on(BSP_RELAY_LIGHT));
    if (air_ok) console_printf("%d", hum_pct);
    console_printf("\r\n");
}

void app_log_start_stop(bool running, const rtc_datetime_t *now)
{
    console_printf("%s:%02d/%02d/20%02d %02d:%02d:%02d\r\n", running ? "#START" : "#STOP",
                   now->day, now->month, now->year, now->hour, now->min, now->sec);
}
