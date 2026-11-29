#include "relay.h"

void relay_set(relay_t *me, bool on)     { if (me) do_write(me->pin, on == me->active_high); }
bool relay_is_on(const relay_t *me)      { return me && me->pin && (me->pin->bStatus == me->active_high); }
