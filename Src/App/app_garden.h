#ifndef APP_GARDEN_H
#define APP_GARDEN_H
#include "app_state.h"

void app_garden_init(void);                  /* gọi sau bsp_init */
void app_garden_step(void);                  /* gọi liên tục */
const app_state_t *app_garden_state(void);
#endif
