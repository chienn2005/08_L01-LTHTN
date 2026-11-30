/* Builds the device objects for THIS board from board.h and exposes them through bsp.h. */
#include "bsp.h"
#include "board.h"
#include "adc_dma_port.h"
#include "delay_us.h"
#include "do.h"
#include "di.h"
#include "relay.h"
#include "hw390.h"
#include "lm393.h"
#include "dht11.h"
#include "scheduler.h"

/* bStatus mirrors the reset level CubeMX sets in MX_GPIO_Init: relays Low, sensor data High (released). */
static do_t relay_pin[BSP_RELAY_COUNT] = {
    [BSP_RELAY_PUMP]  = { .port = BOARD_RELAY_PUMP_PORT,  .pin = BOARD_RELAY_PUMP_PIN,  .bStatus = false },
    [BSP_RELAY_FAN]   = { .port = BOARD_RELAY_FAN_PORT,   .pin = BOARD_RELAY_FAN_PIN,   .bStatus = false },
    [BSP_RELAY_LIGHT] = { .port = BOARD_RELAY_LIGHT_PORT, .pin = BOARD_RELAY_LIGHT_PIN, .bStatus = false },
};
static relay_t relay[BSP_RELAY_COUNT] = {
    [BSP_RELAY_PUMP]  = { .pin = &relay_pin[BSP_RELAY_PUMP],  .active_high = BOARD_RELAY_ACTIVE_LEVEL },
    [BSP_RELAY_FAN]   = { .pin = &relay_pin[BSP_RELAY_FAN],   .active_high = BOARD_RELAY_ACTIVE_LEVEL },
    [BSP_RELAY_LIGHT] = { .pin = &relay_pin[BSP_RELAY_LIGHT], .active_high = BOARD_RELAY_ACTIVE_LEVEL },
};

static do_t ow_out = { .port = BOARD_OW_PORT, .pin = BOARD_OW_PIN, .bStatus = true };
static di_t ow_in  = { .port = BOARD_OW_PORT, .pin = BOARD_OW_PIN };
static dht11_t air = { .dq_out = &ow_out, .dq_in = &ow_in };

static hw390_t soil = {
    .adc_idx = BOARD_ADC_IDX_SOIL, .vref_mv = BOARD_VREF_MV, .adc_max = BOARD_ADC_MAX,
    .dry_mv = HW390_DRY_MV_DEFAULT,
};

static di_t    light_do = { .port = BOARD_LIGHT_DO_PORT, .pin = BOARD_LIGHT_DO_PIN };
static lm393_t light    = { .do_pin = &light_do, .ao_idx = BOARD_ADC_IDX_LIGHT, .dark_high = BOARD_LIGHT_DARK_HIGH };

static di_t button[BSP_BTN_COUNT] = {
    [BSP_BTN_UP]   = { .port = BOARD_BTN_UP_PORT,   .pin = BOARD_BTN_UP_PIN },
    [BSP_BTN_DOWN] = { .port = BOARD_BTN_DOWN_PORT, .pin = BOARD_BTN_DOWN_PIN },
    [BSP_BTN_SET]  = { .port = BOARD_BTN_SET_PORT,  .pin = BOARD_BTN_SET_PIN },
    [BSP_BTN_NEXT] = { .port = BOARD_BTN_NEXT_PORT, .pin = BOARD_BTN_NEXT_PIN },
};

void bsp_init(void)
{
    /* CubeMX leaves the pins Low, which means "on" for an active-low relay: set "off" per board.h */
    for (int i = 0; i < BSP_RELAY_COUNT; i++) relay_set(&relay[i], false);
    delay_us_init();
    adc_dma_start(BOARD_ADC, BOARD_ADC_DMA, BOARD_ADC_STREAM, BOARD_ADC_NCH);
    bsp_uart_console_init();
}

bool bsp_button_pressed(bsp_button_t id)
{
    return id < BSP_BTN_COUNT && di_read(&button[id]) == BOARD_BTN_ACTIVE_LEVEL;
}

/* HAL dùng chung SysTick: HAL_Delay và timeout chỉ đúng khi ui32TicksPerSecond = 1000 */
void SchedulerPortSysTickStart(uint32_t ui32TicksPerSecond)
{
    SysTick_Config(SystemCoreClock / ui32TicksPerSecond);
    NVIC_SetPriority(SysTick_IRQn, TICK_INT_PRIORITY);    /* SysTick_Config hạ ưu tiên, trả lại mức của HAL */
}

/* shortcut: counts DWT cycles, wraps if not called for 25 s; use the RTOS tick once FreeRTOS is in */
uint32_t bsp_millis(void)
{
    static uint32_t last, ms;
    uint32_t per_ms = SystemCoreClock / 1000u, n = (DWT->CYCCNT - last) / per_ms;
    last += n * per_ms;
    ms += n;
    return ms;
}

void     bsp_relay_set(bsp_relay_t id, bool on) { if (id < BSP_RELAY_COUNT) relay_set(&relay[id], on); }
bool     bsp_relay_is_on(bsp_relay_t id)        { return id < BSP_RELAY_COUNT && relay_is_on(&relay[id]); }
uint8_t  bsp_soil_percent(void)                 { return hw390_read_percent(&soil); }
bool     bsp_is_dark(void)                      { return lm393_is_dark(&light); }
uint16_t bsp_light_raw(void)                    { return lm393_read_raw(&light); }
uint32_t bsp_air_read(int16_t *temp_x10, uint8_t *hum_pct) { return dht11_read(&air, temp_x10, hum_pct); }

uint16_t bsp_soil_raw(void)                     { return adc_dma_get(BOARD_ADC_IDX_SOIL); }
uint32_t bsp_adc_to_mv(uint16_t raw)            { return (uint32_t)raw * BOARD_VREF_MV / BOARD_ADC_MAX; }
bool     bsp_light_do_raw(void)                 { return di_read(&light_do); }
