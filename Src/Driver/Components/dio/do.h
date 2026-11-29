/* Digital output driver (portable header: no MCU types).
 * port/pin are opaque here; the BSP fills them with the MCU's own names
 * (STM32: a GPIO_TypeDef* and an LL_GPIO_PIN_x mask straight from CubeMX's main.h). */
#ifndef DO_H_
#define DO_H_
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    void     *port;
    uint32_t  pin;
    bool      bStatus;   /* last level written; set it to the pin's reset level in the initializer */
} do_t;

void do_set(do_t *me);
void do_reset(do_t *me);
void do_write(do_t *me, bool level);
void do_toggle(do_t *me);
#endif
