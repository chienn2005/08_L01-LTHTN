#include "adc_dma_port.h"
#include "stm32f4xx_ll_adc.h"
#include "stm32f4xx_ll_dma.h"
#include "delay_us.h"

static volatile uint16_t buf[ADC_DMA_MAX_CH]; /* DMA writes here; volatile because CPU never sees the writes */
static uint32_t nch;                          /* channels actually scanned; 0 until started */

void adc_dma_start(ADC_TypeDef *adc, DMA_TypeDef *dma, uint32_t stream, uint32_t n)
{
    if (n > ADC_DMA_MAX_CH) n = ADC_DMA_MAX_CH;
    nch = n;
    LL_DMA_SetPeriphAddress(dma, stream, LL_ADC_DMA_GetRegAddr(adc, LL_ADC_DMA_REG_REGULAR_DATA));
    LL_DMA_SetMemoryAddress(dma, stream, (uint32_t)buf);
    LL_DMA_SetDataLength(dma, stream, n);
    LL_DMA_EnableStream(dma, stream);
    LL_ADC_Enable(adc);
    delay_us(3); /* t_STAB after ADON (RM0090); needs delay_us_init() first, bsp_init does that */
    LL_ADC_REG_StartConversionSWStart(adc);
}

uint16_t adc_dma_get(uint32_t i) { return i < nch ? buf[i] : 0; }  /* 0 also for an unscanned rank */
