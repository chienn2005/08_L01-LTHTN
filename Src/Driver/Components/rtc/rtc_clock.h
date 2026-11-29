/* Đọc và cài đồng hồ thời gian thực (portable header: no MCU types). */
#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H
#include <stdint.h>

typedef struct { uint8_t hour, min, sec, day, month, year; } rtc_datetime_t;   /* year: 0..99 */

void rtc_clock_read(rtc_datetime_t *t);
void rtc_clock_write(const rtc_datetime_t *t);   /* cài giờ và đánh dấu "đã cài giờ" */
#endif
