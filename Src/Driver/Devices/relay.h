/* Relay driver: one relay_t per relay; which pin and polarity is set by the BSP. */
#ifndef RELAY_H_
#define RELAY_H_
#include <stdbool.h>
#include "do.h"

typedef struct {
    do_t *pin;
    bool  active_high;   /* true: pin High = relay on */
} relay_t;

void relay_set(relay_t *me, bool on);
bool relay_is_on(const relay_t *me);
#endif
