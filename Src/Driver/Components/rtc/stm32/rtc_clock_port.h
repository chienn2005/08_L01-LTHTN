/* STM32 HAL part of rtc_clock: the BSP hands in the CubeMX handle. */
#ifndef RTC_CLOCK_PORT_H
#define RTC_CLOCK_PORT_H
#include "stm32f4xx_hal.h"
#include "rtc_clock.h"

#define RTC_CLOCK_SET_MAGIC 0x32F2u     /* ghi vào RTC_BKP_DR0 khi đã cài giờ */

void rtc_clock_init(RTC_HandleTypeDef *h);
#endif
