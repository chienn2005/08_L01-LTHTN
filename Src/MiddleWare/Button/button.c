#include "button.h"

button_event_t button_scan(button_t *me, bool raw, bool autorepeat)
{
    /* Chống dội: phải thấy cùng mức 3 lần liên tiếp (30 ms) */
    if (raw  && me->count < 3) me->count++;
    if (!raw && me->count > 0) me->count--;

    if (me->count == 3 && !me->down) {            /* vừa nhấn */
        me->down = true;
        me->hold = 0;
        return BUTTON_PRESS;
    } else if (me->count == 0) {                  /* đã nhả */
        me->down = false;
    } else if (me->down && autorepeat) {
        /* Giữ quá 0.8 s thì tự lặp mỗi 0.15 s */
        me->hold++;
        if (me->hold >= 80 && (me->hold - 80) % 15 == 0) return BUTTON_REPEAT;
    }
    return BUTTON_NONE;
}
