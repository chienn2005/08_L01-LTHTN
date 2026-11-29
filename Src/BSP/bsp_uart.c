/* USART1 (PA9/PA10) -> console. TX DMA2 Stream7, RX DMA2 Stream2, both channel 4. */
#include "bsp.h"
#include "board.h"
#include "uart_io.h"
#include "console.h"
#include "error_codes.h"

#define TX_SIZE 512
#define RX_SIZE 128
static uint8_t txb[TX_SIZE], rxb[RX_SIZE];
static UsartIo_t con = {
    .hUsart = CONSOLE_USART, .dma = CONSOLE_DMA,
    .tx_stream = CONSOLE_TX_STREAM, .rx_stream = CONSOLE_RX_STREAM, .channel = CONSOLE_DMA_CHANNEL,
    .tx_buf = txb, .rx_buf = rxb, .tx_size = TX_SIZE, .rx_size = RX_SIZE,
};

uint32_t console_putchar(char c)  { return uart_io_write_char(&con, (uint8_t)c); }
uint32_t console_getchar(char *c) { return uart_io_read_byte(&con, (uint8_t *)c); }

uint32_t console_get_available_char(void) { return uart_io_available(&con); }

void DMA2_Stream7_IRQHandler(void) { uart_io_tx_callback(&con); }

void bsp_uart_console_init(void)
{
    uart_io_active(&con);
    /* priority 5: must stay numerically >= configMAX_SYSCALL_INTERRUPT_PRIORITY when FreeRTOS is added */
    NVIC_SetPriority(CONSOLE_TX_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 5, 0));
    NVIC_EnableIRQ(CONSOLE_TX_IRQn);
}
