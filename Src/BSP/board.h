/* Board map: which peripheral/pin is which on THIS board. Change here to port to another board. */
#ifndef BOARD_H_
#define BOARD_H_

/* Board-specific definitions for STM32F407VET6, Chien's task*/
#include "main.h"          /* CubeMX pin names: AOUT_MS, DOUT_LS, DATA_TS, WaterPump, Fan, Light */

/* ADC1 scan order (rank 1 = PA0 soil, rank 2 = PA3 light) via DMA2 Stream0 */
#define BOARD_ADC            ADC1
#define BOARD_ADC_DMA        DMA2
#define BOARD_ADC_STREAM     LL_DMA_STREAM_0
#define BOARD_ADC_NCH        2
#define BOARD_ADC_IDX_SOIL   0
#define BOARD_ADC_IDX_LIGHT  1
#define BOARD_VREF_MV        3300u
#define BOARD_ADC_MAX        4095u            /* 12-bit */

#define BOARD_LIGHT_DO_PORT  DOUT_LS_GPIO_Port    /* PA2 */
#define BOARD_LIGHT_DO_PIN   DOUT_LS_Pin
#define BOARD_LIGHT_DARK_HIGH 1                   /* LM393 module: DO high = dark (verify on Proteus wiring) */
#define BOARD_OW_PORT        DATA_TS_GPIO_Port    /* PD15, DHT11 data, open-drain + external 4.7k */
#define BOARD_OW_PIN         DATA_TS_Pin
#define BOARD_RELAY_PUMP_PORT   WaterPump_GPIO_Port /* PA6 */
#define BOARD_RELAY_PUMP_PIN    WaterPump_Pin
#define BOARD_RELAY_FAN_PORT    Fan_GPIO_Port       /* PC4 */
#define BOARD_RELAY_FAN_PIN     Fan_Pin
#define BOARD_RELAY_LIGHT_PORT  Light_GPIO_Port     /* PE9 */
#define BOARD_RELAY_LIGHT_PIN   Light_Pin
#define BOARD_RELAY_ACTIVE_LEVEL 1             /* relay is active-high: pin High = relay on (confirmed by the team) */

#define BOARD_BTN_UP_PORT    UP_GPIO_Port          /* PA7 */
#define BOARD_BTN_UP_PIN     UP_Pin
#define BOARD_BTN_DOWN_PORT  DOWN_GPIO_Port        /* PC5 */
#define BOARD_BTN_DOWN_PIN   DOWN_Pin
#define BOARD_BTN_SET_PORT   SET_GPIO_Port         /* PB0 */
#define BOARD_BTN_SET_PIN    SET_Pin
#define BOARD_BTN_NEXT_PORT  NEXT_GPIO_Port        /* PE10 */
#define BOARD_BTN_NEXT_PIN   NEXT_Pin
#define BOARD_BTN_ACTIVE_LEVEL 0                   /* pressed = Low (external pull-up) */

/* RTC (LSE on PC14/PC15) */
#define BOARD_RTC_HANDLE     hrtc                  /* HAL handle, main.c */

/* Console: USART1 (PA9/PA10), TX = DMA2 Stream7, RX = DMA2 Stream2, both channel 4 */
#define CONSOLE_USART        USART1
#define CONSOLE_DMA          DMA2
#define CONSOLE_TX_STREAM    LL_DMA_STREAM_7
#define CONSOLE_RX_STREAM    LL_DMA_STREAM_2
#define CONSOLE_DMA_CHANNEL  LL_DMA_CHANNEL_4
#define CONSOLE_TX_IRQn      DMA2_Stream7_IRQn

/* LCD ILI9341 + touch (J1) share SPI2: PB13 SCK, PB14 MISO, PB15 MOSI. LCD reset is wired to NRST. */
#define BOARD_LCD_SPI_HANDLE hspi2                 /* HAL handle, main.c */
#define BOARD_LCD_CS_PORT    LCD_CS_GPIO_Port      /* PB12 */
#define BOARD_LCD_CS_PIN     LCD_CS_Pin
#define BOARD_LCD_DC_PORT    LCD_DC_GPIO_Port      /* PD8 */
#define BOARD_LCD_DC_PIN     LCD_DC_Pin
#define BOARD_TOUCH_CS_PORT  T_CS_GPIO_Port        /* PD9 */
#define BOARD_TOUCH_CS_PIN   T_CS_Pin
#define BOARD_TOUCH_IRQ_PORT T_IRQ_GPIO_Port       /* PD10 */
#define BOARD_TOUCH_IRQ_PIN  T_IRQ_Pin

/* Only the BSP includes this file; drivers get their pins through objects (do_t/di_t/...) built in bsp.c. */
#endif
