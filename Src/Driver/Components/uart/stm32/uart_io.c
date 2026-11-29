#include "uart_io.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_dma.h"
#include "stm32f4xx_ll_usart.h"
#include "error_codes.h"
#include "atomic.h"

/* The header keeps the handles as void*; this STM32 port knows their real types. */
#define U(me) ((USART_TypeDef *)(me)->hUsart)
#define D(me) ((DMA_TypeDef *)(me)->dma)

/* DMA stream n status bits: field offset inside LISR/HISR (and LIFCR/HIFCR). */
static const uint8_t off[4] = {0, 6, 16, 22};
#define OFF(s)      (off[(s) & 3])
#define SR(d, s)    (((s) < 4) ? (d)->LISR : (d)->HISR)
#define TEIF(s)     (1u << (OFF(s) + 3))
#define TCIF(s)     (1u << (OFF(s) + 5))
static void clear_flags(DMA_TypeDef *d, uint32_t s)
{
    if (s < 4) d->LIFCR = 0x3Du << OFF(s); else d->HIFCR = 0x3Du << OFF(s);
}

static void dma_start(UsartIo_t *me, uint32_t stream, uint32_t mem, uint32_t len)
{
    LL_DMA_DisableStream(D(me), stream);
    while (LL_DMA_IsEnabledStream(D(me), stream)) {}
    clear_flags(D(me), stream);
    LL_DMA_SetMemoryAddress(D(me), stream, mem);
    LL_DMA_SetDataLength(D(me), stream, len);
    LL_DMA_EnableStream(D(me), stream);
}

static void tx_kick(UsartIo_t *me) /* caller has IRQs masked or is the TX ISR */
{
    if (!me->active || me->tx_busy || me->tx_head == me->tx_tail) return;
    uint32_t len = (me->tx_head > me->tx_tail ? me->tx_head : me->tx_size) - me->tx_tail;
    me->tx_dma_len = len;
    me->tx_busy = true;
    dma_start(me, me->tx_stream, (uint32_t)(me->tx_buf + me->tx_tail), len);
}

void uart_io_active(UsartIo_t *me)
{
    if (me->hUsart == NULL || me->active) return;
    uint32_t t = me->tx_stream, r = me->rx_stream;
    LL_DMA_ConfigTransfer(D(me), t, LL_DMA_DIRECTION_MEMORY_TO_PERIPH | LL_DMA_MODE_NORMAL |
        LL_DMA_PERIPH_NOINCREMENT | LL_DMA_MEMORY_INCREMENT | LL_DMA_PDATAALIGN_BYTE | LL_DMA_MDATAALIGN_BYTE | LL_DMA_PRIORITY_LOW);
    LL_DMA_SetChannelSelection(D(me), t, me->channel);
    LL_DMA_SetPeriphAddress(D(me), t, LL_USART_DMA_GetRegAddr(U(me)));
    LL_DMA_EnableIT_TC(D(me), t);
    LL_DMA_EnableIT_TE(D(me), t);   /* without this a DMA error leaves tx_busy stuck forever */

    LL_DMA_ConfigTransfer(D(me), r, LL_DMA_DIRECTION_PERIPH_TO_MEMORY | LL_DMA_MODE_CIRCULAR |
        LL_DMA_PERIPH_NOINCREMENT | LL_DMA_MEMORY_INCREMENT | LL_DMA_PDATAALIGN_BYTE | LL_DMA_MDATAALIGN_BYTE | LL_DMA_PRIORITY_LOW);
    LL_DMA_SetChannelSelection(D(me), r, me->channel);
    LL_DMA_SetPeriphAddress(D(me), r, LL_USART_DMA_GetRegAddr(U(me)));

    me->tx_head = me->tx_tail = me->rx_rd = 0;
    me->tx_busy = false;
    LL_USART_Enable(U(me));
    LL_USART_EnableDMAReq_TX(U(me));
    LL_USART_EnableDMAReq_RX(U(me));
    dma_start(me, r, (uint32_t)me->rx_buf, me->rx_size);
    me->active = true;
}

void uart_io_deactive(UsartIo_t *me)
{
    if (me->hUsart == NULL || !me->active) return;
    ENTER_CRITICAL();
    me->active = false;
    LL_USART_DisableDMAReq_TX(U(me));
    LL_USART_DisableDMAReq_RX(U(me));
    LL_DMA_DisableStream(D(me), me->tx_stream);
    LL_DMA_DisableStream(D(me), me->rx_stream);
    me->tx_busy = false;
    EXIT_CRITICAL();
}

bool uart_io_is_active(UsartIo_t *me) { return me->active; }

uint32_t uart_io_write(UsartIo_t *me, const uint8_t *buf, uint32_t n)
{
    uint32_t count = 0;
    ENTER_CRITICAL();                                /* copy + kick in one critical section: no lost-kick race */
    while (count < n) {
        uint32_t next = (me->tx_head + 1) % me->tx_size;
        if (next == me->tx_tail) break;              /* full: drop the rest */
        me->tx_buf[me->tx_head] = buf[count++];
        me->tx_head = next;
    }
    tx_kick(me);
    EXIT_CRITICAL();
    return count;
}

uint32_t uart_io_write_char(UsartIo_t *me, const uint8_t c)
{
    return uart_io_write(me, &c, 1) ? ERROR_OK : ERROR_BUFFER_FULL;
}

void uart_io_tx_callback(UsartIo_t *me)
{
    uint32_t sr = SR(D(me), me->tx_stream);
    if (!(sr & (TCIF(me->tx_stream) | TEIF(me->tx_stream)))) return;
    clear_flags(D(me), me->tx_stream);
    /* On TE the chunk is dropped (partly sent) so the console keeps working instead of jamming. */
    me->tx_tail = (me->tx_tail + me->tx_dma_len) % me->tx_size;
    me->tx_busy = false;
    tx_kick(me);
}

uint32_t uart_io_available(UsartIo_t *me)
{
    if (!me->active) return 0;
    uint32_t wr = me->rx_size - LL_DMA_GetDataLength(D(me), me->rx_stream);
    return (wr + me->rx_size - me->rx_rd) % me->rx_size;
}

void uart_io_rx_callback(UsartIo_t *me)
{
    /* ORE = a byte was lost; clear it so the flag does not stay latched. */
    if (LL_USART_IsActiveFlag_ORE(U(me))) LL_USART_ClearFlag_ORE(U(me));
}

uint32_t uart_io_read_byte(UsartIo_t *me, uint8_t *c)
{
    uart_io_rx_callback(me);
    if (!c || !uart_io_available(me)) return ERROR_BUFFER_EMPTY;
    *c = me->rx_buf[me->rx_rd];
    me->rx_rd = (me->rx_rd + 1) % me->rx_size;
    return ERROR_OK;
}

uint32_t uart_io_read(UsartIo_t *me, uint8_t *buf, uint32_t max_len)
{
    uint32_t n = 0;
    while (n < max_len && uart_io_read_byte(me, &buf[n]) == ERROR_OK) n++;
    return n;
}
