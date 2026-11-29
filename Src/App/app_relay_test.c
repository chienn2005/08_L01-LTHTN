/* Button -> relay test, no console needed. UP: pump on, DOWN: fan on, SET: light on,
 * NEXT: all three on. Relays stay on; the reset button turns everything off. */
#include "app_relay_test.h"
#include "bsp.h"
#include "console.h"

void app_relay_test_step(void)
{
    bool all = bsp_button_pressed(BSP_BTN_NEXT);
    if (all || bsp_button_pressed(BSP_BTN_UP))   bsp_relay_set(BSP_RELAY_PUMP, true);
    if (all || bsp_button_pressed(BSP_BTN_DOWN)) bsp_relay_set(BSP_RELAY_FAN, true);
    if (all || bsp_button_pressed(BSP_BTN_SET))  bsp_relay_set(BSP_RELAY_LIGHT, true);
}

void app_relay_test(void)
{
    bsp_init();   /* all relays off */
    console_printf("relay test: UP=pump DOWN=fan SET=light NEXT=all, reset=off\r\n");
    for (;;) app_relay_test_step();
}
