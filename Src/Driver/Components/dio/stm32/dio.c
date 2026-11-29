/* STM32F4 implementation of do.h / di.h. Pin mode and clock come from CubeMX (MX_GPIO_Init). */
#include "do.h"
#include "di.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_gpio.h"

#define GP(p) ((GPIO_TypeDef *)(p))

void do_set(do_t *me)
{
    if (!me || !me->port) return;
    LL_GPIO_SetOutputPin(GP(me->port), me->pin);    /* BSRR: atomic, safe from tasks and ISRs */
    me->bStatus = true;
}

void do_reset(do_t *me)
{
    if (!me || !me->port) return;
    LL_GPIO_ResetOutputPin(GP(me->port), me->pin);
    me->bStatus = false;
}

void do_write(do_t *me, bool level) { if (level) do_set(me); else do_reset(me); }
void do_toggle(do_t *me)            { if (me) do_write(me, !me->bStatus); }

bool di_read(const di_t *me)
{
    return me && me->port && LL_GPIO_IsInputPinSet(GP(me->port), me->pin);
}
