/* Host test of tools/xnushim_j3/motor.h. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static uint32_t rtc, ctrl, fail, writes;
static uint32_t *R(uint32_t r) { assert(r == 0x808 || r == 0x8f8); return r == 0x808 ? &rtc : &ctrl; }
static int MOT_READ(uint32_t r, uint32_t *v) { *v = *R(r); return 0; }
static int MOT_WRITE(uint32_t r, uint32_t v)
{
    writes++;
    if (fail) { fail--; return -1; }
    if (r == 0x8f8 && !(v & 0x100)) assert((v & 0xff) == 0xd2 && (rtc & 0x20));     /* never on with another voltage or without clock */
    *R(r) = v;
    return 0;
}
#include "../tools/xnushim_j3/motor.h"
int main(void)
{
    rtc = 0xc8; ctrl = 0xf3e4;
    assert(motor_set(1) == 0 && rtc == 0xe8 && ctrl == 0xf0d2);         /* other bits stay */
    assert(motor_set(0) == 0 && ctrl == 0xf3d2 && rtc == 0xe8);
    writes = 0;
    assert(motor_set(1) == 0 && writes == 2);                           /* clock is on already */
    fail = 4; assert(motor_set(0) == 0 && (ctrl & 0x300) == 0x300);     /* off is tried again */
    fail = 5; assert(motor_set(0) == 3);
    fail = 1; assert(motor_set(1) == 2 && (ctrl & 0x100));
    rtc = 0; fail = 1; assert(motor_set(1) == 1 && (ctrl & 0x100));
    {   /* patterns: length, repeat, limits */
        struct motor_pat p; uint32_t w[70], t, on_ms = 0, all = 0, run = 0; int on;
        w[0] = 0; w[1] = MOT_ON | 25; w[2] = 40; w[3] = MOT_ON | 5;
        assert(pat_set(&p, w, 1) && pat_set(&p, w, 66) && !pat_set(&p, w, 4));
        while ((t = pat_next(&p, 10, &on))) { assert(t <= 10); all += t; if (on) on_ms += t; }
        assert(all == 70 && on_ms == 30);
        w[0] = 1; assert(!pat_set(&p, w, 3)); all = 0;
        while ((t = pat_next(&p, 10, &on))) all += t;
        assert(all >= MOT_ALL_MS && all < MOT_ALL_MS + 10);
        w[1] = MOT_ON | 90000; w[2] = MOT_ON | 90000; assert(!pat_set(&p, w, 3)); on_ms = 0;            /* on for ever: 2 s, then nothing */
        while ((t = pat_next(&p, 10, &on))) on_ms += on ? t : 0;
        assert(on_ms == MOT_MAX_MS);
        w[1] = MOT_ON | 1500; w[2] = MOT_ON | 1000; w[3] = 1; assert(!pat_set(&p, w, 4));
        while ((t = pat_next(&p, 10, &on))) { run = on ? run + t : 0; assert(run <= MOT_MAX_MS); }
        w[1] = w[2] = MOT_ON; assert(!pat_set(&p, w, 3) && !pat_next(&p, 10, &on));                     /* only empty steps */
        w[1] = 0; w[2] = MOT_ON | 7; assert(!pat_set(&p, w, 3) && pat_next(&p, 10, &on) == 7 && on);
    }
    puts("motor ok");
    return 0;
}
