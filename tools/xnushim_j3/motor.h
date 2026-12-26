/* Vibration motor: one supply of the power chip SC2723, as sprd_vibrator_2723.c in Samsung's kernel (GPL-2.0) sets it.
 * Needs MOT_READ(reg, &v) and MOT_WRITE(reg, v), both 0 if it worked; write checks what it wrote. */
#define MOT_RTC_EN  0x808u              /* bit 5: the motor's clock */
#define MOT_CTRL    0x8f8u              /* bits 0-7 voltage, 8 off, 9 off while the phone sleeps */
#define MOT_CLK     (1u << 5)
#define MOT_VOLT    0xd2u               /* Samsung's value for this phone */
#define MOT_PD      (1u << 8 | 1u << 9)
#define MOT_MAX_MS  2000u               /* never longer in one go */
#define MOT_ALL_MS  60000u              /* nor a pattern longer than this, repeats included */
#define MOT_STEPS   64u
#define MOT_ON      (1u << 31)          /* a step: milliseconds, this bit = on */

/* iOS's pattern: steps, once or again and again.  run = how long the motor has been on without a break. */
struct motor_pat { uint32_t step[MOT_STEPS], n, repeat, at, left, run, all; };
static int pat_set(struct motor_pat *p, const uint32_t *w, uint32_t words)     /* w: repeat, then the steps */
{
    uint32_t i;
    if (words < 2u || words > MOT_STEPS + 1u)
        return -1;
    p->repeat = w[0] & 1u;
    p->n = words - 1u;
    for (i = 0; i < p->n; i++)
        p->step[i] = w[i + 1u];
    p->at = p->run = p->all = 0;
    p->left = p->step[0] & ~MOT_ON;
    return 0;
}
/* the next piece of at most ms: *on, and its length; 0 = the end */
static uint32_t pat_next(struct motor_pat *p, uint32_t ms, int *on)
{
    uint32_t tries, t;
    for (tries = 0; !p->left; tries++) {
        if (tries > MOT_STEPS)
            return 0;                   /* only empty steps */
        if (++p->at >= p->n) {
            if (!p->repeat)
                return 0;
            p->at = 0;
        }
        p->left = p->step[p->at] & ~MOT_ON;
    }
    if (p->all >= MOT_ALL_MS)
        return 0;
    t = p->left < ms ? p->left : ms;
    *on = !!(p->step[p->at] & MOT_ON) && p->run < MOT_MAX_MS;
    if (!(p->step[p->at] & MOT_ON))
        p->run = 0;
    else if (*on)
        p->run += t;
    p->left -= t;
    p->all += t;
    return t;
}

/* 0, or the step that failed: 1 clock, 2 voltage, 3 switching */
static int motor_set(int on)
{
    uint32_t v, i;
    if (on) {
        if (MOT_READ(MOT_RTC_EN, &v) || (!(v & MOT_CLK) && MOT_WRITE(MOT_RTC_EN, v | MOT_CLK)))
            return 1;
        if (MOT_READ(MOT_CTRL, &v) || MOT_WRITE(MOT_CTRL, (v & ~0xffu) | MOT_VOLT))
            return 2;                   /* voltage first, still off */
        return MOT_READ(MOT_CTRL, &v) || MOT_WRITE(MOT_CTRL, v & ~MOT_PD) ? 3 : 0;
    }
    for (i = 0; i < 5u; i++)            /* off must work */
        if (!MOT_READ(MOT_CTRL, &v) && !MOT_WRITE(MOT_CTRL, v | MOT_PD))
            return 0;
    return 3;
}
