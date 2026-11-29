/* Digital input driver (portable header: no MCU types). Also reads back an open-drain output pin. */
#ifndef DI_H_
#define DI_H_
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    void     *port;
    uint32_t  pin;
} di_t;

bool di_read(const di_t *me);   /* true = pin high; false also for a NULL/unset di_t */
#endif
