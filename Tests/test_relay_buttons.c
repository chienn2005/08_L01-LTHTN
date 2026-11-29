/* Host test of the button -> relay mapping with a fake BSP.
 * gcc -ISrc/App -ISrc/BSP -ISrc/MiddleWare/Console -ISrc/MiddleWare/Common Tests/test_relay_buttons.c Src/App/app_relay_test.c -o /tmp/t && /tmp/t */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bsp.h"
#include "console.h"

void app_relay_test_step(void);

static bool btn[BSP_BTN_COUNT], relay[BSP_RELAY_COUNT];
void bsp_init(void) {}
bool bsp_button_pressed(bsp_button_t id) { return btn[id]; }
void bsp_relay_set(bsp_relay_t id, bool on) { relay[id] = on; }
void console_printf(const char *fmt, ...) { (void)fmt; }

static void press(int b, bool pump, bool fan, bool light)
{
    memset(relay, 0, sizeof relay);          /* as after a reset */
    memset(btn, 0, sizeof btn);
    if (b >= 0) btn[b] = true;
    app_relay_test_step();
    memset(btn, 0, sizeof btn);
    app_relay_test_step();                   /* released: relays must stay on */
    assert(relay[BSP_RELAY_PUMP] == pump && relay[BSP_RELAY_FAN] == fan && relay[BSP_RELAY_LIGHT] == light);
}

int main(void)
{
    press(-1,           false, false, false);
    press(BSP_BTN_UP,   true,  false, false);
    press(BSP_BTN_DOWN, false, true,  false);
    press(BSP_BTN_SET,  false, false, true);
    press(BSP_BTN_NEXT, true,  true,  true);
    puts("relay buttons: OK");
    return 0;
}
