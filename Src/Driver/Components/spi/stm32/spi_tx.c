#include "stm32f4xx_hal.h"
#include "spi_tx.h"

void spi_tx_write(const spi_tx_t *me, const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    HAL_SPI_Transmit((SPI_HandleTypeDef *)me->handle, (uint8_t *)data, len, timeout_ms);
}
