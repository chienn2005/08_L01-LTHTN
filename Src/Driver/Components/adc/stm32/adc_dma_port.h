/* STM32-only part of the ADC driver: only the BSP includes this. */
#ifndef ADC_DMA_PORT_H_
#define ADC_DMA_PORT_H_
#include "stm32f4xx.h"
#include "adc_dma.h"
/* ADC and the DMA stream must already be configured (CubeMX); this arms DMA and starts conversions. */
void adc_dma_start(ADC_TypeDef *adc, DMA_TypeDef *dma, uint32_t stream, uint32_t n_channels);
#endif
