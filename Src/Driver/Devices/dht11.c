#include "dht11.h"
#include "delay_us.h"
#include "atomic.h"
#include "error_codes.h"

#define START_LOW_US 20000u   /* datasheet: >= 18 ms */
#define TIMEOUT_US   100u     /* longest level in a frame is 80 us */
#define SAMPLE_US    40u      /* a high lasts ~27 us for 0, ~70 us for 1 */

static uint8_t wait_for(dht11_t *me, bool level)
{
    for (uint32_t i = 0; i < TIMEOUT_US; i++) {
        if (di_read(me->dq_in) == level) return 1;
        delay_us(1);
    }
    return 0;
}

static uint8_t receive(dht11_t *me, uint8_t d[5])
{
    do_set(me->dq_out);                                   /* release the bus */
    /* answer: low 80 us, high 80 us, then the first bit starts low */
    if (!wait_for(me, false) || !wait_for(me, true) || !wait_for(me, false)) return 0;
    for (uint8_t i = 0; i < 40; i++) {
        if (!wait_for(me, true)) return 0;
        delay_us(SAMPLE_US);
        d[i / 8] = (uint8_t)((d[i / 8] << 1) | di_read(me->dq_in));
        if (!wait_for(me, false)) return 0;
    }
    return 1;
}

uint32_t dht11_read(dht11_t *me, int16_t *temp_x10, uint8_t *hum_pct)
{
    uint8_t d[5] = {0}, ok;
    if (!me || !temp_x10 || !hum_pct) return ERROR_FAIL;
    do_reset(me->dq_out);
    delay_us(START_LOW_US);
    ENTER_CRITICAL();             /* shortcut: interrupts off ~5 ms; use timer capture if an ISR needs faster response */
    ok = receive(me, d);
    EXIT_CRITICAL();
    if (!ok || (uint8_t)(d[0] + d[1] + d[2] + d[3]) != d[4]) return ERROR_FAIL;
    int16_t t = (int16_t)(d[2] * 10 + (d[3] & 0x7F));
    *temp_x10 = (d[3] & 0x80) ? (int16_t)-t : t;          /* bit 7 of the decimal byte = below zero */
    *hum_pct  = d[0];
    return ERROR_OK;
}
