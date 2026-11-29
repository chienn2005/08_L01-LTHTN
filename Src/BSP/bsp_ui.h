/* Board services for the user interface: LCD and clock (portable header: no MCU types). */
#ifndef BSP_UI_H
#define BSP_UI_H
#include "gfx.h"
#include "rtc_clock.h"

void         bsp_ui_init(void);     /* RTC + LCD (xóa đen màn hình); gọi sau CubeMX init */
const gfx_t *bsp_lcd(void);
void         bsp_rtc_read(rtc_datetime_t *t);
void         bsp_rtc_write(const rtc_datetime_t *t);
#endif
