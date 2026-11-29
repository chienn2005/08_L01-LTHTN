/* Board services for the application (portable header: no MCU types).
 * The app talks to the hardware only through these calls. */
#ifndef BSP_H_
#define BSP_H_
#include <stdint.h>
#include <stdbool.h>

typedef enum { BSP_RELAY_PUMP, BSP_RELAY_FAN, BSP_RELAY_LIGHT, BSP_RELAY_COUNT } bsp_relay_t;
typedef enum { BSP_BTN_UP, BSP_BTN_DOWN, BSP_BTN_SET, BSP_BTN_NEXT, BSP_BTN_COUNT } bsp_button_t;

void     bsp_init(void);                         /* start delay timer, ADC+DMA, UART console */
void     bsp_uart_console_init(void);

void     bsp_relay_set(bsp_relay_t id, bool on);
bool     bsp_relay_is_on(bsp_relay_t id);

uint8_t  bsp_soil_percent(void);                 /* HW-390, averaged over HW390_AVG_N calls */
bool     bsp_is_dark(void);                      /* LM393 DO, debounced */
uint16_t bsp_light_raw(void);                    /* LM393 AO, raw ADC */
/* DHT11: deg C * 10 and %RH; blocks ~25 ms, call at most once per second */
uint32_t bsp_air_read(int16_t *temp_x10, uint8_t *hum_pct);

bool     bsp_button_pressed(bsp_button_t id);    /* level right now; debounce is the RC filter on the board */

uint32_t bsp_millis(void);                       /* ms since bsp_init; call at least every 25 s */

/* Raw values for bring-up / diagnostics (no filtering) */
uint16_t bsp_soil_raw(void);                     /* HW-390 AO, raw ADC */
uint32_t bsp_adc_to_mv(uint16_t raw);            /* raw ADC count -> mV with this board's Vref */
bool     bsp_light_do_raw(void);                 /* LM393 DO pin level right now (true = high) */
#endif
