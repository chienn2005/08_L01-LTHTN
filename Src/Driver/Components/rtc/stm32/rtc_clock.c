/* RTC + thạch anh 32.768 kHz + pin CR1220, dùng HAL */
#include "rtc_clock_port.h"

static RTC_HandleTypeDef *rtc;

void rtc_clock_init(RTC_HandleTypeDef *h) { rtc = h; }

void rtc_clock_read(rtc_datetime_t *out)
{
    RTC_TimeTypeDef t = {0};
    RTC_DateTypeDef d = {0};
    /* Phải đọc Time trước rồi Date */
    HAL_RTC_GetTime(rtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(rtc, &d, RTC_FORMAT_BIN);
    out->hour = t.Hours;  out->min = t.Minutes;  out->sec = t.Seconds;
    out->day  = d.Date;   out->month = d.Month;  out->year = d.Year;
}

void rtc_clock_write(const rtc_datetime_t *in)
{
    RTC_TimeTypeDef t = {0};
    RTC_DateTypeDef d = {0};
    t.Hours = in->hour;  t.Minutes = in->min;  t.Seconds = in->sec;
    d.Date  = in->day;   d.Month   = in->month; d.Year = in->year;  d.WeekDay = RTC_WEEKDAY_MONDAY;
    HAL_RTC_SetTime(rtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_SetDate(rtc, &d, RTC_FORMAT_BIN);
    HAL_RTCEx_BKUPWrite(rtc, RTC_BKP_DR0, RTC_CLOCK_SET_MAGIC);
}
