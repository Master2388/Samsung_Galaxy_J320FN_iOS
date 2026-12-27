/*
 * Speaker.  iOS's sound since Run 237, at the end of this file.  Run 231: one beep of half a second from our own kernel, a second after the motor's test buzz.  No interrupts: two DMA channels
 * each take one block of samples to the mixer (left, right), and everything is switched off again.
 */
#include <stdint.h>
extern int j3_pmic_read(uint32_t off, uint32_t *out);
extern int j3_pmic_write(uint32_t off, uint32_t v);
#define ml_io_map     ((uintptr_t (*)(uintptr_t, uint32_t))0x800c0bf5)
#define iosleep       ((void (*)(uint32_t))0x80328fd1)
#define SND_RD   j3_pmic_read
#define SND_WR   j3_pmic_write
#define SND_WAIT iosleep
#include "sound.h"

#define AON_PA   0x402e0000u
#define AHB_PA   0x20e00000u
#define DMA_PA   0x20100000u
#define DIG_PA   0x40000000u            /* codec, digital half */
#define VBC_PA   0x40020000u            /* mixer */
#define BUF_PA   0x9fea0000u            /* uncached 1 MiB section at 0x9fe00000: emmc.c has the first 32 KiB, wifi.c from +0x40000 */
#define REG_SET  0x1000u                /* write-one-to-set and -clear aliases */
#define REG_CLR  0x2000u
#define EB_VBC   (1u << 19)             /* AON + 0 */
#define EB_AUD   (1u << 18 | 1u << 17)
#define RST_VBC  (1u << 20)             /* AON + 8 */
#define RST_AUD  (1u << 19 | 1u << 18)
#define VBC_WHO  0x000ffff0u            /* AON + 0x20: which processor gets the mixer; 0 = this one */
#define DMA_EB   (1u << 5)              /* AHB + 0 */
#define CH       24u                    /* the first of the channels with all registers; 24 left, 25 right */
#define UID_DA0  29u
#define UID_AD0  31u                    /* microphone, left converter */
#define USE_SPEAKER 1u
#define USE_MIC     2u

static uintptr_t aon, ahb, dma, dig, vbc;
static uint32_t dma_was, users;
static volatile uint32_t playing;

static uint32_t rd(uintptr_t a) { return *(volatile uint32_t *)a; }
static void wr(uintptr_t a, uint32_t v) { *(volatile uint32_t *)a = v; __asm__ volatile("dsb" ::: "memory"); }
static void upd(uintptr_t a, uint32_t mask, uint32_t val) { wr(a, (rd(a) & ~mask) | val); }
static uintptr_t chan(uint32_t i) { return dma + 0x1000u + 0x40u * (CH + i); }

/* main chip on; nothing is read before its clock is on */
static int main_on(void)
{
    uint32_t i, k;
    wr(aon + REG_SET, EB_AUD | EB_VBC);
    if ((rd(aon) & (EB_AUD | EB_VBC)) != (EB_AUD | EB_VBC))
        return -1;
    upd(aon + 0x18u, 1u, 1u);           /* 26 MHz for the codec */
    upd(aon + 0x20u, VBC_WHO, 0);
    if (rd(aon + 0x3018u) & 1u << 6)    /* this processor may write to the mixer */
        upd(aon + 0x3018u, 1u << 6, 0);
    wr(aon + 8u + REG_SET, RST_VBC | RST_AUD);
    iosleep(1);
    wr(aon + 8u + REG_CLR, RST_VBC | RST_AUD);
    iosleep(1);
    upd(dig + 0x0cu, 1u << 15 | 0xfu, 2u);      /* 44.1 kHz, no mute */
    wr(dig + 0x38u, 0x9999u);
    wr(dig + 0x3cu, 1u);
    upd(vbc + 0x10u, 0xff00u, 159u << 8);       /* blocks of 160 */
    upd(vbc + 0x3cu, 1u << 14, 1u << 14);
    upd(vbc + 0x48u, 1u << 10 | 1u << 11 | 1u << 12, 0);        /* no equalizer: its values are not set */
    upd(vbc + 0xc8u, 3u, 3u);
    upd(vbc + 0x18u, 1u << 10, 1u << 10);       /* silence in both buffers */
    for (i = 0; i < 2u; i++) {
        upd(vbc + 0x18u, 1u << 9, (1u - i) << 9);
        for (k = 0; k < 160u; k++) {
            wr(vbc, 0);
            wr(vbc + 4u, 0);
        }
    }
    upd(vbc + 0x18u, 1u << 10, 0);
    upd(dig, 1u, 1u);                           /* left converter */
    return 0;
}

static void chan_off(uint32_t i, uint32_t uid)
{
    uintptr_t c = chan(i);
    uint32_t k;
    wr(dma + 0x2000u + 4u * (uid - 1u), 0);
    if (rd(c + 0x08u) & 1u) {
        wr(c, 1u);
        for (k = 0; k < 20u && !(rd(c) & 1u << 16); k++)
            iosleep(1);
        wr(c + 0x08u, 0);
        wr(c, 0);
    }
}

static struct hs hs;
static volatile uint32_t mic_hs, hs_bad;       /* recording from the headset; steps that failed */
uint32_t j3_hs_button(uint32_t eic) { return hs_look(&hs, eic); }       /* buttons.c, every 20 ms */

/* Supplies and main chip, shared by speaker and microphone (users); every change holds the power lock. */
static uint32_t base_on(uint32_t who)
{
    if (!aon) aon = ml_io_map(AON_PA, 0x4000u);
    if (!ahb) ahb = ml_io_map(AHB_PA, 0x3000u);
    if (!dma) dma = ml_io_map(DMA_PA, 0x4000u);
    if (!dig) dig = ml_io_map(DIG_PA, 0x1000u);
    if (!vbc) vbc = ml_io_map(VBC_PA, 0x1000u);
    if (!aon || !ahb || !dma || !dig || !vbc)
        return 1u;
    if (users) {
        users |= who;
        return 0;
    }
    users = who;
    dma_was = rd(ahb) & DMA_EB;
    hs.hold = 10;                               /* the reset takes the headset's supply away for a moment */
    if (snd_run(snd_supply, SND_N(snd_supply), 1))
        return 2u;
    if (hs.on) {
        hs_bad += snd_run(hs_on, SND_N(hs_on), 0) + snd_run(jack_on, SND_N(jack_on), 0);
        hs.hold = 5;
    }
    return main_on() ? 3u : 0;
}
static uint32_t base_off(uint32_t who)
{
    uint32_t bad;
    users &= ~who;
    if (users)
        return 0;
    bad = snd_run(snd_base_off, SND_N(snd_base_off), 0);
    if (!hs.on)
        bad += snd_run(snd_ref_off, SND_N(snd_ref_off), 0);
    if ((rd(aon) & (EB_AUD | EB_VBC)) == (EB_AUD | EB_VBC))
        upd(dig, 1u, 0);
    wr(aon + REG_CLR, EB_AUD | EB_VBC);
    if (!dma_was)
        wr(ahb + REG_CLR, DMA_EB);
    return bad;
}

/* Speaker, earpiece (Run 252) or headphones (Run 258): what iOS wants, and what is on. */
enum { TO_SPEAKER, TO_EAR, TO_HP, TO_BOTH };     /* both: speaker and headphones (Run 259) */
static volatile uint32_t out_want, out_now;
static uint32_t output_on(void)
{
    out_now = out_want;
    if (out_now == TO_EAR)
        return snd_run(ear_path, SND_N(ear_path), 1) ? 6u : 0;
    if (out_now >= TO_HP) {
        upd(dig, 1u << 2, 1u << 2);     /* right converter */
        if (snd_run(hp_path, SND_N(hp_path) - (out_now == TO_BOTH), 1))         /* together: not even for a moment with the other wiring */
            return 8u;
        if (out_now == TO_BOTH && (snd_run(both_path, SND_N(both_path), 1) || snd_run(snd_amp_on, SND_N(snd_amp_on), 1)))
            return 9u;
        return 0;
    }
    if (snd_run(snd_path, SND_N(snd_path), 1))
        return 4u;
    return snd_run(snd_amp_on, SND_N(snd_amp_on), 1) ? 5u : 0;
}
static uint32_t output_off(void)
{
    uint32_t bad = out_now == TO_EAR ? snd_run(ear_off, SND_N(ear_off), 0) : out_now >= TO_HP ? snd_run(hp_off, SND_N(hp_off), 0) : 0;
    if (out_now >= TO_HP)
        upd(dig, 1u << 2, 0);
    return bad + snd_run(snd_off, SND_N(snd_off), 0);   /* the amplifier in any case */
}

/* 0 = on, amplifier too; else the part that failed: 1 no registers, 2 supplies, 3 main chip, 4 way to the speaker, 5 amplifier, 6 earpiece, 8 headphones, 9 both (7: changing over) */
static uint32_t power_on(void)
{
    uint32_t r = base_on(USE_SPEAKER);
    if (r)
        return r;
    playing = 1;
    return output_on();
}

/* r = what power_on said; 0 = every step worked */
static uint32_t power_off(uint32_t r)
{
    uint32_t bad;
    if (r == 1u)
        return 0;
    bad = output_off();
    playing = 0;
    if (!r) {
        upd(vbc + 0x18u, 3u << 13 | (users & USE_MIC ? 0 : 1u << 15), 0);
        chan_off(0, UID_DA0);
        chan_off(1, UID_DA0 + 1u);
    }
    return bad + base_off(USE_SPEAKER);
}

/*
 * iOS's sound (Run 237).  The plug-in J3Codec in mediaserverd gives pieces of samples with a call of the graphics service (mali.c,
 * selector 53).  The hardware is switched on and off by a thread of its own, because that takes time and the plug-in may not wait.
 */
#define iolock_alloc  ((void *(*)(void))0x8032969d)
#define iolock_mach   ((void *(*)(void *))0x80329749)
#define mtx_lock      ((void (*)(void *))0x800c2ae9)
#define mtx_unlock    ((void (*)(void *))0x800c2b79)
#define mtx_sleep     ((int (*)(void *, uint32_t, void *, uint32_t))0x80026db9)
#define wakeup        ((int (*)(void *, int, int))0x8002ca11)
#define thread_start  ((int (*)(void (*)(void *, int), void *, void **))0x80042c15)
#define NODE_PA       (BUF_PA + 0xa000u)        /* behind the ring: the DMA's list, two pieces for each side that point at each other */
#define TICK_MS       20u
#define QUIET_OFF     75u                       /* 1.5 s without data: off */
#define MAX_FAILS     3u
#define BUF2_PA       (BUF_PA + 0x20000u)       /* the same ring for the right side, behind the microphone's */
_Static_assert(RING_LEN * 2u <= 0xa000u && RING_LEN % 320u == 0, "ring");

extern int j3_just_lit(void);                   /* disp.c */
enum { OFF, STARTING, ON, STOPPING };
static struct snd_ring ring;
static void *lock, *power;             /* power: held while something is switched on or off */
static volatile uint32_t state, want, quiet, fails, last_err, starts;

/* As Samsung's driver: the channel itself only knows where the list is. */
static void ring_on(void)
{
    uint32_t i, k, m;
    wr(ahb + REG_SET, DMA_EB);
    for (i = 0; i < 2u; i++) {
        uintptr_t c = chan(i);
        for (k = 0; k < 2u; k++) {
            volatile uint32_t *n = (volatile uint32_t *)(NODE_PA + (i * 2u + k) * 0x40u);
            for (m = 0; m < 16u; m++)
                n[m] = 0;
            n[2] = 1u << 12 | 1u << 4;
            n[4] = (i ? BUF2_PA : BUF_PA) + k * RING_LEN;       /* half of the ring, in bytes */
            n[5] = VBC_PA + 4u * i;
            n[6] = 1u << 30 | 1u << 28 | 1u << 21 | 1u << 20 | 320u;
            n[7] = RING_LEN;
            n[8] = RING_LEN;
            n[9] = 2u;
            n[12] = NODE_PA + (i * 2u + (k ^ 1u)) * 0x40u + 0x10u;
        }
        for (m = 0; m < 0x40u; m += 4u)
            wr(c + m, 0);
        wr(c + 0x08u, 1u << 12 | 1u << 4);
        wr(c + 0x10u, i ? BUF2_PA : BUF_PA);
        wr(c + 0x14u, VBC_PA + 4u * i);
        wr(c + 0x30u, NODE_PA + i * 0x80u + 0x10u);
        wr(dma + 0x2000u + 4u * (UID_DA0 + i - 1u), CH + i + 1u);
        wr(c + 0x08u, 1u << 12 | 1u << 4 | 1u);
    }
    upd(vbc + 0x18u, 3u << 13 | 1u << 15, 3u << 13 | 1u << 15);
}

static void speaker(void *arg, int x)
{
    uint32_t r;
    (void)arg; (void)x;
    mtx_lock(lock);
    for (;;) {
        while (!want)
            mtx_sleep(lock, 0, (void *)&want, 0);
        want = quiet = 0;
        ring.buf2 = (volatile uint32_t *)BUF2_PA;
        ring_reset(&ring, (volatile uint32_t *)BUF_PA, j3_just_lit() ? RING_GAP2 : RING_GAP);
        state = STARTING;
        starts++;
        mtx_unlock(lock);
        mtx_lock(power);
        r = power_on();
        if (!r)
            ring_on();
        mtx_unlock(power);
        mtx_lock(lock);
        if (r) {
            last_err = r;
            fails++;
        } else {
            state = ON;
            while (quiet++ < QUIET_OFF) {
                mtx_unlock(lock);
                iosleep(TICK_MS);
                if (out_now != out_want) {      /* the other output, while the ring goes on */
                    mtx_lock(power);
                    r = output_off() ? 7u : output_on();
                    mtx_unlock(power);
                }
                mtx_lock(lock);
                ring_track(&ring, (rd(chan(0) + 0x10u) - BUF_PA) / 2u);
                if (r) {
                    last_err = r;
                    fails++;
                    r = 0;                      /* the data still runs: power_off has to stop it */
                    break;
                }
            }
        }
        state = STOPPING;
        mtx_unlock(lock);
        mtx_lock(power);
        if (power_off(r))
            last_err |= 1u << 4;
        mtx_unlock(power);
        mtx_lock(lock);
        state = OFF;
    }
}

/*
 * Microphone.  On only while iOS takes samples from it (an app records), off half a second after the last time.
 */
#define REC_PA        (BUF_PA + 0xb000u)        /* behind the speaker's list */
#define REC_NODE_PA   (REC_PA + REC_LEN * 2u)
#define MIC_QUIET_OFF 25u
_Static_assert(REC_LEN % 320u == 0 && 0xb000u + REC_LEN * 2u + 0x80u <= 0x20000u && 0x20000u + RING_LEN * 2u <= 0x60000u, "microphone ring");
static struct rec_ring rec;
static volatile uint32_t mic_state, mic_want, mic_quiet, mic_fails, mic_err, mic_starts;

static uint32_t mic_on(void)
{
    uint32_t r = base_on(USE_MIC), i, k;
    uintptr_t c;
    if (r)
        return r;
    mic_hs = hs.on && hs.mic;
    if (snd_run(mic_path, SND_N(mic_path) - 1u, 1) || (mic_hs && snd_run(mic_from_hs, SND_N(mic_from_hs), 1)) ||
        snd_run(mic_path + SND_N(mic_path) - 1u, 1, 1))
        return 4u;
    upd(dig + 0x18u, 0xfu, 8u);                 /* the converter works at 32 kHz ... */
    upd(dig, 0xau, 0xau);
    upd(vbc + 0x10u, 0xffu, 159u);              /* blocks of 160 */
    upd(vbc + 0x90u, 2u, 2u);
    iosleep(1);
    upd(vbc + 0x90u, 2u, 0);
    upd(vbc + 0x90u, 0x19u, 0x11u);             /* ... and the mixer makes 44.1 kHz of it */
    wr(ahb + REG_SET, DMA_EB);
    for (i = 0; i < REC_LEN / 2u; i++)
        ((volatile uint32_t *)REC_PA)[i] = 0;
    for (k = 0; k < 2u; k++) {
        volatile uint32_t *n = (volatile uint32_t *)(REC_NODE_PA + k * 0x40u);
        for (i = 0; i < 16u; i++)
            n[i] = 0;
        n[2] = 1u << 12 | 1u << 4;
        n[4] = VBC_PA + 8u;
        n[5] = REC_PA + k * REC_LEN;
        n[6] = 1u << 30 | 1u << 28 | 1u << 20 | 320u;       /* 16 bit; the source stays */
        n[7] = REC_LEN;
        n[8] = REC_LEN;
        n[9] = 2u << 16;
        n[12] = REC_NODE_PA + (k ^ 1u) * 0x40u + 0x10u;
    }
    c = chan(2);
    for (i = 0; i < 0x40u; i += 4u)
        wr(c + i, 0);
    wr(c + 0x08u, 1u << 12 | 1u << 4);
    wr(c + 0x10u, VBC_PA + 8u);
    wr(c + 0x14u, REC_PA);
    wr(c + 0x30u, REC_NODE_PA + 0x10u);
    wr(dma + 0x2000u + 4u * (UID_AD0 - 1u), CH + 3u);
    wr(c + 0x08u, 1u << 12 | 1u << 4 | 1u);
    upd(vbc + 0xc8u, 1u << 2, 1u << 2);
    upd(vbc + 0x18u, 1u << 11 | 1u << 15, 1u << 11 | 1u << 15);
    return 0;
}
static uint32_t mic_power_off(uint32_t r)
{
    uint32_t bad;
    if (r == 1u)
        return 0;
    bad = snd_run(mic_off, SND_N(mic_off), 0);
    if (!r) {
        upd(vbc + 0x18u, 1u << 11 | (users & USE_SPEAKER ? 0 : 1u << 15), 0);
        upd(vbc + 0xc8u, 1u << 2, 0);
        upd(vbc + 0x90u, 0x11u, 0);
        upd(dig, 0xau, 0);
        chan_off(2, UID_AD0);
    }
    return bad + base_off(USE_MIC);
}
static uint32_t mic_at(void) { return (rd(chan(2) + 0x14u) - REC_PA) / 2u; }
static void microphone(void *arg, int x)
{
    uint32_t r, i;
    (void)arg; (void)x;
    mtx_lock(lock);
    for (;;) {
        while (!mic_want)
            mtx_sleep(lock, 0, (void *)&mic_want, 0);
        mic_want = mic_quiet = 0;
        mic_state = STARTING;
        mic_starts++;
        mtx_unlock(lock);
        mtx_lock(power);
        r = mic_on();
        mtx_unlock(power);
        mtx_lock(lock);
        if (r) {
            mic_err = r;
            mic_fails++;
        } else {
            rec = (struct rec_ring) { .buf = (const volatile uint32_t *)REC_PA };
            mic_state = ON;
            while (mic_quiet++ < MIC_QUIET_OFF) {
                mtx_unlock(lock);
                iosleep(TICK_MS);
                mtx_lock(lock);
                rec_track(&rec, mic_at());
            }
        }
        mic_state = STOPPING;
        mtx_unlock(lock);
        mtx_lock(power);
        if (mic_power_off(r))
            mic_err |= 1u << 4;
        mtx_unlock(power);
        for (i = 0; !r && i < REC_LEN / 2u; i++)        /* nothing of it stays in memory */
            ((volatile uint32_t *)REC_PA)[i] = 0;
        mtx_lock(lock);
        mic_state = OFF;
    }
}

static int sound_threads(void)
{
    static void *th, *th2;
    void *l = iolock_alloc(), *p = iolock_alloc();
    if (!l || !p)
        return -1;
    power = iolock_mach(p);
    lock = iolock_mach(l);
    if (thread_start(speaker, 0, &th)) {
        fails = MAX_FAILS;
        last_err = 0xfu;
    }
    if (thread_start(microphone, 0, &th2)) {
        mic_fails = MAX_FAILS;
        mic_err = 0xfu;
    }
    return 0;
}

/* n samples from the microphone, silence while there are none.  out as below: state and errors, samples ahead, holes and lost, starts. */
int j3_mic_call(int16_t *pcm, uint32_t n, uint64_t *out)
{
    uint32_t i;
    if (!lock && sound_threads())
        return -1;
    mtx_lock(lock);
    mic_quiet = 0;
    if (mic_state == ON) {
        rec_track(&rec, mic_at());
        rec_get(&rec, pcm, n);
    } else {
        for (i = 0; i < n; i++)
            pcm[i] = 0;
        if (mic_fails < MAX_FAILS && mic_state != STARTING) {
            mic_want = 1;
            wakeup((void *)&mic_want, 0, 0);
        }
    }
    out[0] = mic_state | mic_err << 8 | mic_fails << 16;
    out[1] = rec.lag;
    out[2] = rec.holes << 16 | (rec.lost & 0xffffu);
    out[3] = mic_starts;
    mtx_unlock(lock);
    return 0;
}

/* Headphones plugged in?  out: 0 no, 1 yes, 2 not known yet (this part was just switched on); then what the chip said.  The answer is input 8 of the
 * power chip, the one that Samsung's driver uses (h2w, 1 = plugged); buttons.c lets it through.  A(0x74) shows the same in bit 9. */
int j3_jack_call(uint64_t *out)
{
    uint32_t v[6] = { 0 }, i, ready;
    static const uint16_t from[6] = { 0x100u, 0x674u, 0x668u, 0x600u, 0x800u, 0x104u };
    if (!lock && sound_threads())
        return -1;
    mtx_lock(power);
    ready = !j3_pmic_read(0x800u, &v[0]) && (v[0] & 3u << 4) == 3u << 4 && !j3_pmic_read(0x668u, &v[0]) && (v[0] & 0x07e0u) == 0x0320u;
    i = snd_run(jack_on, SND_N(jack_on), 0);
    if (i)
        ready = 0;
    for (i = 0; i < 6u; i++)
        if (j3_pmic_read(from[i], &v[i]))
            ready = 0;
    /* the headset's own supply, and the microphone when it comes or goes during a recording (Run 260) */
    if (ready && v[5] & 1u << 8 && (v[0] >> 8 & 1u) != hs.on) {
        if (!hs.on) {
            hs.hold = 25;
            hs_bad += snd_run(hs_on, SND_N(hs_on), 0);
            hs.on = 1;
        } else {
            hs.on = 0;
            hs_bad += snd_run(hs_off, SND_N(hs_off), 0);
            if (!users)
                hs_bad += snd_run(snd_ref_off, SND_N(snd_ref_off), 0);
        }
    }
    if (mic_state == ON && mic_hs != (hs.on && hs.mic)) {
        mic_hs = !mic_hs;
        hs_bad += mic_hs ? snd_run(mic_from_hs, SND_N(mic_from_hs), 0) : snd_run(mic_from_main, SND_N(mic_from_main), 0);
    }
    mtx_unlock(power);
    if (!(v[5] & 1u << 8))
        ready = 0;
    out[0] = ready ? v[0] >> 8 & 1u : 2u;
    out[1] = v[0] << 16 | (v[1] & 0xffffu);
    out[2] = v[2] << 16 | (v[3] & 0xffffu);
    out[3] = v[4] << 16 | (hs_bad & 0xffu) << 8 | (mic_state == ON && mic_hs) << 3 | hs.down << 2 | hs.mic << 1 | hs.on;
    return 0;
}

/* op: 0 iOS stops playing, 1 it starts, 2 samples; 1 and 2 with 0x100: to the earpiece, with 0x200: to the headphones, then two values (left, right) for each moment; 0x300: both, then the two values are speaker, headphones.  out (4): state and errors, samples ahead, holes and lost pieces, starts and corrections. */
int j3_sound_call(uint32_t op, const int16_t *pcm, uint32_t bytes, uint64_t *out)
{
    int e = 0;
    uint32_t to = op >> 8 & 3u;
    op &= 0xffu;
    if (!lock && (op != 1u || sound_threads()))
        return -1;
    mtx_lock(lock);
    if (op)
        out_want = to;
    if (!op) {
        ring.ended = 1;
        if (quiet < QUIET_OFF - 25u)
            quiet = QUIET_OFF - 25u;            /* what is in the ring is still played */
        mic_quiet = MIC_QUIET_OFF;
        mic_want = 0;
    } else if (fails < MAX_FAILS) {
        quiet = 0;
        if (state == OFF || state == STOPPING) {
            want = 1;
            wakeup((void *)&want, 0, 0);
        } else if (op == 2u) {
            if (state == ON)
                ring_track(&ring, (rd(chan(0) + 0x10u) - BUF_PA) / 2u);
            e = to >= TO_HP ? ring_put_sides(&ring, pcm, bytes / 4u, 2) : ring_put(&ring, pcm, bytes / 2u);
        }
    } else {
        e = -1;
    }
    if (out) {
        out[0] = state | last_err << 8 | fails << 16;
        out[1] = ring.lead;
        out[2] = ring.holes << 16 | (ring.lost & 0xffffu);
        out[3] = starts << 16 | (ring.nudged & 0xffffu);
    }
    mtx_unlock(lock);
    return e;
}

/* before a restart or power-off: the power chip keeps its settings */
void j3_sound_stop(void)
{
    uint32_t v;
    if (playing && !j3_pmic_read(0x600u, &v) && v & 1u << 13)
        (void)j3_pmic_write(0x600u, v & ~(1u << 13));
    if (playing && out_now != TO_SPEAKER && !j3_pmic_read(0x64cu, &v))
        (void)j3_pmic_write(0x64cu, v & ~0xfff0u);
}
