/* On-chip ADC reader (portable header). Values come from a scan-mode ADC + circular DMA buffer. */
#ifndef ADC_DMA_H_
#define ADC_DMA_H_
#include <stdint.h>
#define ADC_DMA_MAX_CH 8
uint16_t adc_dma_get(uint32_t rank_index);   /* latest raw value of the Nth rank; 0 if not started / out of range */
#endif
