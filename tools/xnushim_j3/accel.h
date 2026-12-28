/* accel.h: motion sensor Bosch BMA254 (I2C2, 0x18) for battery.c, which owns that bus.  Registers as in Samsung's public driver drivers/sensor/bma2x2.c
 * (GPL-2.0).  Only the upper byte of each axis: at +/- 2 g that is 64 steps for 1 g, enough to tell how the phone is held (Run 264).
 * The chip sits turned in the phone ("accel_place" 3 in its device tree): x = -y of the chip, y = x of the chip.  After that, checked in TWRP on
 * 28 December: upright y > 0, top of the phone to the left x > 0, to the right x < 0, screen up z > 0. */
#include <stdint.h>
#define ACC_ADDR     0x18u
#define ACC_ID       0x00u      /* 0xfa: BMA254 or 255 */
#define ACC_RANGE    0x0fu      /* 3: +/- 2 g */
#define ACC_BW       0x10u      /* 8: 7.8 Hz, takes shaking out */
#define ACC_MODE     0x11u      /* 0 working, 0x80 suspended */
/* In the commpage behind the torch's words: a mark with a counter, and the axes with a flag. */
#define ACC_SHARE_OFF 0xd78u
#define ACC_MARK     0x41430000u        /* "AC", low half: readings */
static __attribute__((unused)) int8_t acc_neg(uint32_t v) { int32_t s = -(int32_t)(int8_t)v; return (int8_t)(s > 127 ? 127 : s); }
/* the chip's upper bytes of x, y, z -> bits 0-7 x, 8-15 y, 16-23 z as the phone is held, 24 valid; 25-27 proximity sensor (battery.c), 28-31 failures */
static __attribute__((unused)) uint32_t acc_word(uint32_t x, uint32_t y, uint32_t z)
{
    return (uint8_t)acc_neg(y) | (x & 0xffu) << 8 | (z & 0xffu) << 16 | 1u << 24;
}

/* For apps (Run 268): all 12 bits, 1024 for 1 g, as iOS counts them: the pull of the earth, so upright is y = -1 g and screen up is z = -1 g.
 * lo, hi: registers 2/3, 4/5, 6/7.  Bits 0-15 x, 16-31 y, 32-47 z, 48-63 a counter. */
#define ACC_BW_SLOW  8u         /* 7.8 Hz */
#define ACC_BW_APPS  10u        /* 31 Hz */
static __attribute__((unused)) int32_t acc_12(uint32_t v) { return (int32_t)(int16_t)(v & 0xfff0u) / 16; }
static __attribute__((unused)) uint64_t acc_fine(uint32_t x, uint32_t y, uint32_t z, uint32_t n)
{
    return (uint64_t)(uint16_t)acc_12(y) | (uint64_t)(uint16_t)-acc_12(x) << 16 | (uint64_t)(uint16_t)-acc_12(z) << 32 | (uint64_t)(n & 0xffffu) << 48;
}
