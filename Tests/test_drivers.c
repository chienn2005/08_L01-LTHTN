/* Host test for Driver/Devices. Note: no board.h / main.h on the include path - the drivers must not need them.
   gcc -Wall -I Tests/stub -I Src/Driver/Components/adc -I Src/Driver/Components/delay -I Src/Driver/Components/dio -I Src/Driver/Devices \
       -I Src/MiddleWare/Common -I Src/MiddleWare/Common/ports/stm32f4xx Tests/test_drivers.c \
       Src/Driver/Devices/hw390.c Src/Driver/Devices/dht11.c Src/Driver/Devices/lm393.c Src/Driver/Devices/relay.c \
       -o /tmp/t && /tmp/t */
#include <assert.h>
#include <stdio.h>
#include "hw390.h"
#include "dht11.h"
#include "lm393.h"
#include "relay.h"
#include "adc_dma.h"
#include "delay_us.h"

/* fake on-chip drivers */
static uint16_t fake_adc;
static bool     fake_in;
uint16_t adc_dma_get(uint32_t i) { (void)i; return fake_adc; }
static void dht_release(void);
void do_set(do_t *me)            { me->bStatus = true; dht_release(); }
void do_reset(do_t *me)          { me->bStatus = false; }
void do_write(do_t *me, bool l)  { if (l) do_set(me); else do_reset(me); }
void do_toggle(do_t *me)         { do_write(me, !me->bStatus); }
/* DHT11 waveform: time advances only through delay_us; t = us since the bus was released */
static const uint8_t *frame;     /* NULL = plain pin, level = fake_in */
static uint32_t now, released;
static bool dht_level(uint32_t t)
{
    if (t < 30)  return true;
    if (t < 110) return false;
    if (t < 190) return true;
    t -= 190;
    for (int i = 0; i < 40; i++) {
        uint32_t high = (frame[i / 8] & (0x80 >> (i % 8))) ? 70 : 27;
        if (t < 50) return false;
        if (t < 50 + high) return true;
        t -= 50 + high;
    }
    return t >= 50;
}
bool di_read(const di_t *me)     { (void)me; return frame ? dht_level(now - released) : fake_in; }
void delay_us(uint32_t u)        { now += u; }
static void dht_release(void)    { released = now; }

int main(void)
{
    hw390_t soil = { .adc_idx = 0, .vref_mv = 3300, .adc_max = 4095, .dry_mv = HW390_DRY_MV_DEFAULT };
    assert(hw390_adc_to_percent(&soil, 0) == 100);
    assert(hw390_adc_to_percent(&soil, 4095) == 0);
    assert(hw390_adc_to_percent(&soil, 3724) == 0);          /* 3.0 V exactly */
    assert(hw390_adc_to_percent(&soil, 1862) == 50);         /* ~1.5 V */
    /* moving average: first call fills the window, then one new sample per call */
    fake_adc = 1000; assert(hw390_read_percent(&soil) == hw390_adc_to_percent(&soil, 1000));
    fake_adc = 2000; assert(hw390_read_percent(&soil) == hw390_adc_to_percent(&soil, (1000 * (HW390_AVG_N - 1) + 2000) / HW390_AVG_N));
    for (int i = 1; i < HW390_AVG_N; i++) hw390_read_percent(&soil);
    assert(hw390_read_percent(&soil) == hw390_adc_to_percent(&soil, 2000));
    /* two sensors keep separate filters (the point of the refactor) */
    hw390_t soil2 = soil; soil2.filled = 0; soil2.idx = 0;
    fake_adc = 0; assert(hw390_read_percent(&soil2) == 100);
    assert(soil.win[0] != 0);

    do_t dq_out = { .bStatus = true }; di_t dq_in = {0}; dht11_t air = { &dq_out, &dq_in };
    int16_t t = 1234; uint8_t h = 77;
    fake_in = true;  assert(dht11_read(&air, &t, &h) != 0);   /* no answer */
    fake_in = false; assert(dht11_read(&air, &t, &h) != 0);   /* bus stuck low */
    static const uint8_t bad[5] = {55, 0, 28, 4, 0};
    frame = bad;     assert(dht11_read(&air, &t, &h) != 0);   /* wrong checksum */
    assert(t == 1234 && h == 77);                             /* outputs untouched on error */
    static const uint8_t good[5] = {55, 0, 28, 4, 87};
    frame = good;    assert(dht11_read(&air, &t, &h) == 0 && t == 284 && h == 55);
    static const uint8_t cold[5] = {40, 0, 1, 0x85, 174};
    frame = cold;    assert(dht11_read(&air, &t, &h) == 0 && t == -15 && h == 40);
    frame = 0;

    /* LM393 DO debounce, dark_high polarity */
    di_t dpin = {0}; lm393_t l = { .do_pin = &dpin, .dark_high = true };
    fake_in = false; assert(!lm393_is_dark(&l));
    fake_in = true;  for (int i = 0; i < LM393_STABLE_N - 1; i++) assert(!lm393_is_dark(&l));
    assert(lm393_is_dark(&l));
    fake_in = false; lm393_is_dark(&l); lm393_is_dark(&l);
    fake_in = true;  assert(lm393_is_dark(&l));
    lm393_t inv = { .do_pin = &dpin, .dark_high = false };  /* inverted module: high = light */
    fake_in = true;  assert(!lm393_is_dark(&inv));

    /* relay polarity */
    do_t rp = {0}; relay_t r = { &rp, true }, rl = { &rp, false };
    relay_set(&r, true);  assert(rp.bStatus && relay_is_on(&r));
    relay_set(&rl, true); assert(!rp.bStatus && relay_is_on(&rl));   /* active-low: on = pin low */
    puts("ok");
    return 0;
}
