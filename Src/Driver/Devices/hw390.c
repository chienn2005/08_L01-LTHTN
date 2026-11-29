#include "hw390.h"
#include "adc_dma.h"

uint8_t hw390_adc_to_percent(const hw390_t *me, uint16_t adc)
{
    uint32_t mv = (uint32_t)adc * me->vref_mv / me->adc_max;
    if (mv >= me->dry_mv) return 0;
    return (uint8_t)((me->dry_mv - mv) * 100u / me->dry_mv);
}

/* Averaging raw ADC before converting avoids bias from the 0 % clamp. */
uint8_t hw390_read_percent(hw390_t *me)
{
    uint16_t s = adc_dma_get(me->adc_idx);
    if (!me->filled) {                   /* first call: fill the window so the output does not ramp from 0 */
        for (uint8_t i = 0; i < HW390_AVG_N; i++) me->win[i] = s;
        me->filled = 1;
    }
    me->win[me->idx] = s;
    me->idx = (uint8_t)((me->idx + 1) % HW390_AVG_N);
    uint32_t sum = 0;
    for (uint8_t i = 0; i < HW390_AVG_N; i++) sum += me->win[i];
    return hw390_adc_to_percent(me, (uint16_t)(sum / HW390_AVG_N));
}
