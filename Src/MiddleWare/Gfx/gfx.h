/* Vẽ hình chữ nhật, hình tròn, chữ lên màn hình RGB565 bất kỳ (nối qua window/write). */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>

/* Tạo màu RGB565 từ 3 thành phần đỏ, lục, lam (0..255) */
#define RGB(r, g, b)  ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

/* Màu RGB565 */
#define BLACK   0x0000
#define WHITE   0xFFFF
#define GREEN   0x07E0
#define DGREEN  0x0320
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define ORANGE  0xFD20
#define GRAY    0x4208

typedef struct {
    void  *ctx;                                                      /* đối tượng màn hình */
    void (*window)(void *ctx, int x0, int y0, int x1, int y1);
    void (*write)(void *ctx, const uint8_t *data, uint16_t len);
} gfx_t;

void gfx_fill(const gfx_t *me, int x, int y, int w, int h, uint16_t color);       /* tô hình chữ nhật */
void gfx_text(const gfx_t *me, int x, int y, const char *s, uint16_t fg, uint16_t bg, int size); /* viết chữ, size 1..4 */
void gfx_circle(const gfx_t *me, int cx, int cy, int r, uint16_t color);          /* hình tròn đặc */
void gfx_round(const gfx_t *me, int x, int y, int w, int h, int r, uint16_t color); /* chữ nhật bo góc */
#endif
