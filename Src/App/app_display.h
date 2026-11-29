#ifndef APP_DISPLAY_H
#define APP_DISPLAY_H
#include "app_state.h"
#include "gfx.h"

void app_display_update(const gfx_t *lcd, app_state_t *st);  /* gọi mỗi 500 ms và ngay sau khi nhấn phím */
#endif
