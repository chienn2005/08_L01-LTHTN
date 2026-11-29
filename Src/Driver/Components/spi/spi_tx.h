/* Blocking SPI transmit (portable header: no MCU types).
 * handle is opaque here; the BSP fills it (STM32 HAL: SPI_HandleTypeDef*). */
#ifndef SPI_TX_H
#define SPI_TX_H
#include <stdint.h>

typedef struct { void *handle; } spi_tx_t;

void spi_tx_write(const spi_tx_t *me, const uint8_t *data, uint16_t len, uint32_t timeout_ms);
#endif
