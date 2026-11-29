/* Màn hình TFT ILI9341 320x240 qua SPI */
#include "ili9341.h"

static void lcd_cmd(ili9341_t *me, uint8_t c)
{
    do_reset(&me->dc);    /* DC = 0: lệnh */
    do_reset(&me->cs);
    spi_tx_write(&me->spi, &c, 1, 10);
    do_set(&me->cs);
}

void ili9341_data(ili9341_t *me, const uint8_t *data, uint16_t len)
{
    do_set(&me->dc);      /* DC = 1: dữ liệu */
    do_reset(&me->cs);
    spi_tx_write(&me->spi, data, len, 100);
    do_set(&me->cs);
}

/* Chọn vùng (x0,y0)-(x1,y1) để ghi điểm ảnh */
void ili9341_window(ili9341_t *me, int x0, int y0, int x1, int y1)
{
    uint8_t d[4];
    lcd_cmd(me, 0x2A);  d[0] = x0 >> 8; d[1] = x0; d[2] = x1 >> 8; d[3] = x1; ili9341_data(me, d, 4);
    lcd_cmd(me, 0x2B);  d[0] = y0 >> 8; d[1] = y0; d[2] = y1 >> 8; d[3] = y1; ili9341_data(me, d, 4);
    lcd_cmd(me, 0x2C);
}

/* Chuỗi lệnh khởi động đầy đủ cho ILI9341: {lệnh, số byte, các byte dữ liệu} */
static const uint8_t init_seq[] = {
    0xEF, 3, 0x03, 0x80, 0x02,
    0xCF, 3, 0x00, 0xC1, 0x30,                 /* Power control B */
    0xED, 4, 0x64, 0x03, 0x12, 0x81,           /* Power on sequence */
    0xE8, 3, 0x85, 0x00, 0x78,                 /* Driver timing A */
    0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,     /* Power control A */
    0xF7, 1, 0x20,                             /* Pump ratio */
    0xEA, 2, 0x00, 0x00,                       /* Driver timing B */
    0xC0, 1, 0x23,                             /* Power control 1 */
    0xC1, 1, 0x10,                             /* Power control 2 */
    0xC5, 2, 0x3E, 0x28,                       /* VCOM 1 */
    0xC7, 1, 0x86,                             /* VCOM 2 */
    0x36, 1, 0x28,                             /* Màn hình ngang 320x240 (lật thì thử 0xE8) */
    0x3A, 1, 0x55,                             /* 16 bit/điểm ảnh */
    0xB1, 2, 0x00, 0x18,                       /* Tần số quét */
    0xB6, 3, 0x08, 0x82, 0x27,                 /* Display function */
    0xF2, 1, 0x00,                             /* Tắt 3 gamma */
    0x26, 1, 0x01,                             /* Gamma curve */
    0xE0, 15, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
              0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,   /* Gamma dương */
    0xE1, 15, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
              0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,   /* Gamma âm */
};

void ili9341_init(ili9341_t *me)
{
    do_set(&me->cs);
    me->delay_ms(150);                              /* reset cứng đi theo NRST */

    lcd_cmd(me, 0x01);  me->delay_ms(120);              /* reset mềm */

    unsigned i = 0;
    while (i < sizeof(init_seq)) {               /* gửi lần lượt từng lệnh trong bảng */
        uint8_t cmd = init_seq[i++];
        uint8_t n   = init_seq[i++];
        lcd_cmd(me, cmd);
        ili9341_data(me, &init_seq[i], n);
        i += n;
    }

    lcd_cmd(me, 0x11);  me->delay_ms(120);              /* thoát chế độ ngủ */
    lcd_cmd(me, 0x29);  me->delay_ms(20);               /* bật hiển thị */
}
