#ifndef APP_MENU_H
#define APP_MENU_H
#include "app_state.h"

bool app_menu_scan(app_state_t *st);   /* gọi mỗi 10 ms; trả về true nếu có phím (để vẽ lại màn hình ngay) */
#endif
