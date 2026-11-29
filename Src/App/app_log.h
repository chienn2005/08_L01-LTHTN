#ifndef APP_LOG_H_
#define APP_LOG_H_
#include <stdint.h>
#include <stdbool.h>
#include "rtc_clock.h"
/* Sends "DATA,ms,soil,dark,temp,pump,fan,light,hum" on the console;
 * temp and hum are empty when air_ok is false.
 * The column order must match tools/uart_logger.py. */
void app_log_data(uint32_t ms, uint8_t soil_pct, bool dark, bool air_ok, int16_t temp_x10, uint8_t hum_pct);
/* Sends "#START:dd/mm/20yy hh:mm:ss" or "#STOP:..." (uart_logger.py skips these lines). */
void app_log_start_stop(bool running, const rtc_datetime_t *now);
#endif
