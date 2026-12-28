/* prox.h: proximity sensor Capella CM36672P for battery.c (Run 265).  It hangs on two GPIO lines of its own (SDA 8, SCL 10, address 0x60); its light is
 * switched by GPIO 141, and GPIO 95 is low while something is near.  Registers, values and order as in Samsung's public driver
 * drivers/sensor/cm36672p.c (GPL-2.0) and the phone's device tree; tried in TWRP on 28 December: nothing 0, hand 3 cm away 25, touching 134.
 * The includer provides px_pull(line, low): pull a line low or let go of it (as i2c-gpio does: output, then 0, every time), px_read(): SDA, px_wait(): a quarter of a bit. */
#include <stdint.h>
#define PX_ADDR   0x60u
#define PX_SDA    0
#define PX_SCL    1
static uint32_t px_bad;     /* where the last failure was: 1 write, 2 read; register << 4; byte << 8, 0xf = read back something else, value << 16 */
enum { PX_CONF1 = 3, PX_CONF3 = 4, PX_CANC = 5, PX_LOW = 6, PX_HIGH = 7, PX_DATA = 8 };
#define PX_CONF1_ON  0x03a8u
#define PX_CONF1_OFF 0x0001u
static const uint16_t px_on[5][2] = { { PX_CONF1, PX_CONF1_ON }, { PX_CONF3, 0x4310u }, { PX_LOW, 12u }, { PX_HIGH, 18u }, { PX_CANC, 3u } };

static void px_clock(int low) { px_pull(PX_SCL, low); px_wait(); px_wait(); }
static void px_start(void)      /* also in the middle of a transfer */
{
    px_pull(PX_SDA, 0); px_wait(); px_clock(0);
    px_pull(PX_SDA, 1); px_wait(); px_clock(1);
}
static void px_stop(void) { px_pull(PX_SDA, 1); px_wait(); px_clock(0); px_pull(PX_SDA, 0); px_wait(); px_wait(); }
static uint32_t px_bit(uint32_t v)      /* sends a bit and returns what the line said */
{
    uint32_t r;
    px_pull(PX_SDA, !v); px_wait(); px_clock(0);
    r = px_read();
    px_clock(1);
    return r;
}
static int px_put(uint32_t b)           /* 0 = the chip took it */
{
    int i;
    for (i = 7; i >= 0; i--)
        px_bit(b >> i & 1u);
    return (int)px_bit(1u);
}
static uint32_t px_get(int last)
{
    uint32_t i, v = 0;
    for (i = 0; i < 8u; i++)
        v = v << 1 | px_bit(1u);
    px_bit(last ? 1u : 0u);
    return v;
}
static int px_put_all(uint32_t reg, uint32_t v)         /* which byte was refused, 0 = none */
{
    px_start();
    return px_put(PX_ADDR << 1) ? 1 : px_put(reg) ? 2 : px_put(v & 0xffu) ? 3 : px_put(v >> 8 & 0xffu) ? 4 : 0;
}
static int px_write(uint32_t reg, uint32_t v)
{
    int n = px_put_all(reg, v);
    px_stop();
    if (n)
        px_bad = 1u | reg << 4 | (uint32_t)n << 8;
    return n ? -1 : 0;
}
static int px_word(uint32_t reg, uint32_t *v)
{
    int bad;
    px_start();
    bad = px_put(PX_ADDR << 1) || px_put(reg);
    if (!bad) {
        px_start();
        bad = px_put(PX_ADDR << 1 | 1u);
    }
    if (!bad) {
        *v = px_get(0);
        *v |= px_get(1) << 8;
    }
    px_stop();
    if (bad)
        px_bad = 2u | reg << 4;
    return bad ? -1 : 0;
}
static int px_switch(int on)            /* 0 = done and read back */
{
    uint32_t i, v = 0;
    if (!on)
        return px_write(PX_CONF1, PX_CONF1_OFF);
    for (i = 0; i < 5u; i++)
        if (px_write(px_on[i][0], px_on[i][1]))
            return -1;
    if (px_word(PX_CONF1, &v))
        return -1;
    if (v != PX_CONF1_ON)
        px_bad = 0xf02u | PX_CONF1 << 4 | v << 16;
    return v == PX_CONF1_ON ? 0 : -1;
}
