/* Chống dội + tự lặp khi giữ phím. Gọi button_scan mỗi 10 ms. */
#ifndef BUTTON_H
#define BUTTON_H
#include <stdbool.h>

typedef struct {
    int  count;   /* số lần quét liên tiếp thấy phím nhấn (0..3) */
    bool down;    /* trạng thái đã chống dội */
    int  hold;    /* số lần quét (x10 ms) đã giữ phím */
} button_t;

typedef enum { BUTTON_NONE, BUTTON_PRESS, BUTTON_REPEAT } button_event_t;

button_event_t button_scan(button_t *me, bool raw_pressed, bool autorepeat);
#endif
