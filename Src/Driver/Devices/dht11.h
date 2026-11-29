/* DHT11 temperature + humidity sensor on one data wire. The pin is open-drain with an external pull-up:
 * dq_out drives it, dq_in reads it back. Both point at the same pin.
 * Leave at least 1 s (2 s recommended) between reads and after power-up. */
#ifndef DHT11_H_
#define DHT11_H_
#include <stdint.h>
#include "do.h"
#include "di.h"

typedef struct {
    do_t *dq_out;
    di_t *dq_in;
} dht11_t;

/* Blocks about 25 ms. temp_x10 = deg C * 10, hum_pct = %RH.
 * ERROR_FAIL on no answer / bad checksum; outputs are then left untouched. */
uint32_t dht11_read(dht11_t *me, int16_t *temp_x10, uint8_t *hum_pct);
#endif
