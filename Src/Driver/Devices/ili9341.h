/* Màn hình TFT ILI9341 320x240 qua SPI. SPI, chân CS/DC và hàm delay do BSP đưa vào.
 * Chân reset cứng không điều khiển ở đây. */
#ifndef ILI9341_H
#define ILI9341_H
#include <stdint.h>
#include "spi_tx.h"
#include "do.h"

typedef struct {
    spi_tx_t spi;
    do_t     cs, dc;
    void   (*delay_ms)(uint32_t ms);
} ili9341_t;

void ili9341_init(ili9341_t *me);
void ili9341_window(ili9341_t *me, int x0, int y0, int x1, int y1);   /* chọn vùng (x0,y0)-(x1,y1) để ghi điểm ảnh */
void ili9341_data(ili9341_t *me, const uint8_t *data, uint16_t len);  /* RGB565, byte cao trước */
#endif
