#include "lm393.h"
#include "adc_dma.h"

/* The reported state changes only after LM393_STABLE_N consecutive reads agree,
   so a comparator chattering at dusk does not toggle the lamp relay. One read per call. */
bool lm393_is_dark(lm393_t *me)
{
    bool raw = (di_read(me->do_pin) == me->dark_high);
    if (!me->inited) { me->state = raw; me->inited = true; me->run = 0; return raw; }
    if (raw == me->state) { me->run = 0; return me->state; }
    if (++me->run >= LM393_STABLE_N) { me->state = raw; me->run = 0; }
    return me->state;
}

uint16_t lm393_read_raw(const lm393_t *me) { return adc_dma_get(me->ao_idx); }
