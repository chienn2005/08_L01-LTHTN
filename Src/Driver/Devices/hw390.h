/* HW-390 capacitive soil moisture sensor on an ADC channel.
 * Inverse linear: 0 V (wet) = 100 %, >= dry_mv (dry) = 0 %. */
#ifndef HW390_H_
#define HW390_H_
#include <stdint.h>

#define HW390_AVG_N         1      /* moving-average window in calls; 1 = no averaging, value follows within one sample period */
#define HW390_DRY_MV_DEFAULT 3000u /* per assignment: 3.0 V = fully dry */

typedef struct {
    uint32_t adc_idx;              /* rank index in the ADC scan */
    uint16_t vref_mv, adc_max;     /* ADC reference and full-scale count */
    uint16_t dry_mv;
    /* filter state: leave zero in the initializer */
    uint16_t win[HW390_AVG_N];
    uint8_t  idx, filled;
} hw390_t;

uint8_t hw390_adc_to_percent(const hw390_t *me, uint16_t adc);   /* pure: no hardware access */
uint8_t hw390_read_percent(hw390_t *me);                         /* averaged over the last HW390_AVG_N calls */
#endif
