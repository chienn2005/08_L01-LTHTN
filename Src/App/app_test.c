/* Bring-up test for Chien's part, driven from a serial terminal (115200 8N1).
 *   1 / 2 / 3  toggle relay pump / fan / light      0  all relays off
 *   s          print one status line now             a  auto-print every second on/off
 *   k          relay stress: click each relay 20x    r  reset DHT11 ok/err counters
 *   h          help
 * Soil and light are sampled once per second, the DHT11 every 2 s. A reset of the board shows
 * up as the banner being printed again. Portable: only bsp.h / console / delay_us. */
#include "app_test.h"
#include "bsp.h"
#include "console.h"
#include "delay_us.h"
#include "error_codes.h"

#define TICK_US     10000u   /* main loop tick: 10 ms */
#define TICKS_1S    100u
#define AIR_READ_AT  80u     /* in the second half of every 2nd second, so the first read is 1.8 s after boot */

static const char *const relay_name[BSP_RELAY_COUNT] = { "pump", "fan", "light" };

static uint8_t  soil_pct;
static bool     dark;
static int16_t  temp_x10;
static uint8_t  hum_pct;
static bool     temp_valid;
static uint32_t temp_ok, temp_err;

static void help(void)
{
    console_printf("keys: 1/2/3 relay pump/fan/light, 0 all off, s status, a auto on/off,\r\n"
                   "      k relay stress, r reset temp counters, h help\r\n");
}

static void print_temp(void)
{
    if (!temp_valid) { console_printf("temp=ERR"); return; }
    int16_t a = temp_x10 < 0 ? (int16_t)-temp_x10 : temp_x10;
    console_printf("temp=%s%d.%dC hum=%u%%", temp_x10 < 0 ? "-" : "", a / 10, a % 10, hum_pct);
}

static void status(uint32_t tick)
{
    uint16_t sraw = bsp_soil_raw();
    console_printf("[%6us] soil raw=%4u %4umV %3u%% | light AO=%4u DO=%u dark=%u | ",
                   tick / TICKS_1S, sraw, bsp_adc_to_mv(sraw), soil_pct,
                   bsp_light_raw(), bsp_light_do_raw(), dark);
    print_temp();
    console_printf(" ok=%u err=%u | relay P%u F%u L%u\r\n", temp_ok, temp_err,
                   bsp_relay_is_on(BSP_RELAY_PUMP), bsp_relay_is_on(BSP_RELAY_FAN),
                   bsp_relay_is_on(BSP_RELAY_LIGHT));
}

static void relay_toggle(bsp_relay_t id)
{
    bsp_relay_set(id, !bsp_relay_is_on(id));
    console_printf("relay %s -> %s\r\n", relay_name[id], bsp_relay_is_on(id) ? "ON" : "off");
}

/* Clicks every relay 20 times. If the board resets (relay coil noise on GND) the banner reappears. */
static void relay_stress(void)
{
    console_printf("relay stress: 20 clicks each, watch for a reset banner...\r\n");
    for (uint32_t id = 0; id < BSP_RELAY_COUNT; id++) {
        for (int i = 0; i < 20; i++) { bsp_relay_set((bsp_relay_t)id, !bsp_relay_is_on((bsp_relay_t)id)); delay_us(100000); }
        bsp_relay_set((bsp_relay_t)id, false);
        console_printf("  %s done\r\n", relay_name[id]);
    }
    console_printf("relay stress finished, no reset\r\n");
}

void app_test(void)
{
    bool autoprint = true;
    uint32_t tick = 0, phase = 0;

    bsp_init();
    console_printf("\r\n=== Smart Garden bring-up test (Chien) ===\r\n");
    help();

    for (;;) {
        char c;
        while (console_getchar(&c) == ERROR_OK) {
            switch (c) {
            case '1': relay_toggle(BSP_RELAY_PUMP);  break;
            case '2': relay_toggle(BSP_RELAY_FAN);   break;
            case '3': relay_toggle(BSP_RELAY_LIGHT); break;
            case '0': for (uint32_t i = 0; i < BSP_RELAY_COUNT; i++) bsp_relay_set((bsp_relay_t)i, false);
                      console_printf("all relays off\r\n"); break;
            case 's': status(tick); break;
            case 'a': autoprint = !autoprint; console_printf("auto-print %s\r\n", autoprint ? "on" : "off"); break;
            case 'k': relay_stress(); break;
            case 'r': temp_ok = temp_err = 0; console_printf("temp counters reset\r\n"); break;
            case 'h': help(); break;
            default: break;   /* ignore CR/LF and other keys */
            }
        }

        if (phase == 0) {                      /* once per second */
            soil_pct = bsp_soil_percent();
            dark     = bsp_is_dark();
        } else if (phase == AIR_READ_AT) {
            if ((tick / TICKS_1S) % 2 == 1) {
                int16_t v;
                uint8_t h;
                temp_valid = (bsp_air_read(&v, &h) == ERROR_OK);
                if (temp_valid) { temp_x10 = v; hum_pct = h; temp_ok++; } else temp_err++;
            }
            if (autoprint) status(tick);
        }

        delay_us(TICK_US);                     /* shortcut: busy-wait tick, fine for a bench test only */
        tick++;
        if (++phase >= TICKS_1S) phase = 0;
    }
}
