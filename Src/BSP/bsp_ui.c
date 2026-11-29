#include "board.h"
#include "bsp_ui.h"
#include "ili9341.h"
#include "rtc_clock_port.h"

extern SPI_HandleTypeDef hspi2;     /* CubeMX, main.c */
extern RTC_HandleTypeDef hrtc;

static ili9341_t lcd = {
    .spi = { &BOARD_LCD_SPI_HANDLE },
    .cs  = { .port = BOARD_LCD_CS_PORT, .pin = BOARD_LCD_CS_PIN, .bStatus = true },
    .dc  = { .port = BOARD_LCD_DC_PORT, .pin = BOARD_LCD_DC_PIN },
    .delay_ms = HAL_Delay,
};

static void lcd_window(void *ctx, int x0, int y0, int x1, int y1) { ili9341_window(ctx, x0, y0, x1, y1); }
static void lcd_write(void *ctx, const uint8_t *d, uint16_t n)    { ili9341_data(ctx, d, n); }

static const gfx_t gfx = { &lcd, lcd_window, lcd_write };

void bsp_ui_init(void)
{
    rtc_clock_init(&BOARD_RTC_HANDLE);
    ili9341_init(&lcd);
    gfx_fill(&gfx, 0, 0, 320, 240, BLACK);
}

const gfx_t *bsp_lcd(void) { return &gfx; }
void bsp_rtc_read(rtc_datetime_t *t)        { rtc_clock_read(t); }
void bsp_rtc_write(const rtc_datetime_t *t) { rtc_clock_write(t); }
