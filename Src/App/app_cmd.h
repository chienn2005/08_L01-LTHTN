#ifndef APP_CMD_H
#define APP_CMD_H
#include "app_state.h"

void app_cmd_poll(app_state_t *st);   /* đọc UART, không chờ; thực thi khi nhận đủ một dòng */
#endif
