/* LM393 light sensor module: DO (comparator) on a digital input, AO on an ADC channel. */
#ifndef LM393_H_
#define LM393_H_
#include <stdint.h>
#include <stdbool.h>
#include "di.h"

#define LM393_STABLE_N 1        /* DO must read the new level this many calls in a row before the state flips; 1 = no debounce */

typedef struct {
    di_t    *do_pin;
    uint32_t ao_idx;            /* rank index in the ADC scan */
    bool     dark_high;         /* true: DO high = dark (typical module); depends on wiring in Proteus */
    /* debounce state: leave zero in the initializer */
    bool     state, inited;
    uint8_t  run;
} lm393_t;

bool     lm393_is_dark(lm393_t *me);         /* debounced */
uint16_t lm393_read_raw(const lm393_t *me);  /* AO, raw ADC count */
#endif
