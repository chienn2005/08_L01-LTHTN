/* Non-blocking USART driver, same API as the course's usart_io but DMA-based:
 * TX = ring of bytes sent in chunks by DMA (one IRQ per chunk), RX = circular DMA polled via NDTR.
 * One UsartIo_t per USART instance (multiton); every function takes it as `me`.
 * Portable header: no MCU types; the implementation lives in uart/<mcu>/uart_io.c. */
#ifndef UART_IO_H_
#define UART_IO_H_
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void          *hUsart;                          /* MCU's USART handle (STM32: USART_TypeDef*), opaque here */
    void          *dma;                             /* MCU's DMA controller (STM32: DMA_TypeDef*) */
    uint32_t       tx_stream, rx_stream, channel;   /* STM32: LL_DMA_STREAM_x / LL_DMA_CHANNEL_x */
    uint8_t       *tx_buf, *rx_buf;
    uint32_t       tx_size, rx_size;                /* TX ring holds tx_size-1 bytes */
    volatile uint32_t tx_head, tx_tail, tx_dma_len;
    volatile bool  tx_busy;
    uint32_t       rx_rd;                           /* single reader only */
    bool           active;
} UsartIo_t;

void     uart_io_active(UsartIo_t *me);             /* USART must already be configured+enabled (CubeMX) */
void     uart_io_deactive(UsartIo_t *me);
bool     uart_io_is_active(UsartIo_t *me);
uint32_t uart_io_read_byte(UsartIo_t *me, uint8_t *c);                       /* ERROR_OK / ERROR_BUFFER_EMPTY */
uint32_t uart_io_read(UsartIo_t *me, uint8_t *buf, uint32_t max_len);        /* returns bytes read */
uint32_t uart_io_write(UsartIo_t *me, const uint8_t *buf, uint32_t n);       /* returns bytes queued, never blocks */
uint32_t uart_io_write_char(UsartIo_t *me, const uint8_t c);                 /* ERROR_OK / ERROR_BUFFER_FULL */
uint32_t uart_io_available(UsartIo_t *me);                                   /* bytes waiting in RX */
void     uart_io_rx_callback(UsartIo_t *me);        /* optional: from USART IRQ, clears ORE (RX itself is DMA) */
void     uart_io_tx_callback(UsartIo_t *me);        /* from the TX DMA stream IRQ handler */
#endif
