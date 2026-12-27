/*
 * The speaker without iOS: order and values as in Samsung's kernel (GPL-2.0, sound/soc/sprd: sprd-codec.c, sprd-audio-power.c, vbc.c,
 * __sprd_audio_sc8835l.h), checked against the registers read while that driver played in TWRP (docs/SOUND.md).
 * Needs SND_RD(reg, &v) and SND_WR(reg, v) for the power chip, 0 if it worked, and SND_WAIT(ms).
 */
#define SND_SAMPLES 22080u              /* half a second at 44.1 kHz, 138 blocks of 160 */
#define SND_PEAK    8000                /* 12 dB below full: the level that was heard in TWRP; do not raise */
#define SND_QUIET   800u                /* silence at the end: the mixer repeats its last blocks when no more data comes */
#define MIC_GAIN    48u                 /* 0 to 63, nearly 1 dB each: 12 and 40 were tried in TWRP; 40 heard the beep 33 dB below full */
#define A(r)        (0x600u + (r))      /* codec, analog half */
#define G(r)        (0x800u + (r))      /* power chip, general */

struct snd_step { uint16_t reg, mask, val, ms; };

static const struct snd_step snd_supply[] = {
    { G(0x00), 1u << 4, 1u << 4, 0 },   /* the audio part's registers */
    { G(0xa4), 0xffff, 0, 0 },          /* its supplies do not follow the phone's sleep */
    { G(0x0c), 7u << 9, 7u << 9, 1 },   /* reset */
    { G(0x0c), 7u << 9, 0, 1 },
    { A(0x00), 1u << 9, 1u << 9, 1 },   /* VB */
    { A(0x04), 1u << 15, 1u << 15, 1 }, /* reference */
    { A(0x04), 1u << 14, 1u << 14, 1 }, /* its current */
    { A(0x04), 1u << 13, 1u << 13, 0 }, /* common voltage */
    { A(0x08), 7u << 13, 5u << 13, 2 }, /* 3.3 V */
    { A(0x04), 1u << 12, 1u << 12, 1 },
    { A(0x00), 1u << 8, 1u << 8, 5 },   /* VBO */
    { G(0x04), 3u, 3u, 0 },             /* clocks: 6.5 MHz and the link between the chips */
    { G(0xfc), 1u << 1, 1u << 1, 0 },
    { G(0x08), 1u << 4, 1u << 4, 0 },
    { G(0xe8), 1u << 8, 1u << 8, 1 },   /* crystal */
};
static const struct snd_step snd_path[] = {
    { A(0x5c), 0xff06, 0xee06, 0 },     /* currents for this revision of the chip */
    { A(0x04), 0x0c01, 0x0c01, 0 },
    { A(0x24), 1u << 12, 1u << 12, 0 },
    { A(0x00), 1u << 4, 1u << 4, 0 },
    { A(0x1c), 1u << 11, 1u << 11, 0 }, /* converter clock, driver clock */
    { A(0x1c), 1u << 8, 1u << 8, 0 },
    { A(0x8c), 1u << 9, 1u << 9, 0 },   /* data for the left converter */
    { A(0x44), 7u << 13, 2u << 13, 0 }, /* -2.5 dB, as Samsung */
    { A(0x24), 1u << 15, 1u << 15, 0 }, /* left converter */
    { A(0x24), 0x01b8, 1u << 4, 0 },    /* output for the speaker; headphones, earpiece and the other output off */
    { A(0x34), 0xff00, 1u << 13, 0 },   /* fed by the left converter only */
    { A(0x48), 0xf000, 10u << 12, 0 },  /* +6 dB, Samsung's default; +3 dB in Runs 239 and 240 */
    { A(0x0c), 7u << 11, 0, 0 },        /* amplifier: current, 3.6 V, off above 4.35 V */
    { A(0x0c), 7u << 8, 7u << 8, 0 },
    { A(0x14), 7u << 13, 7u << 13, 0 },
    { A(0x00), 1u << 11, 1u << 11, 0 },
    { A(0x2c), 0xf000, 1u << 13, 0 },   /* class AB */
    { A(0x00), 1u << 14, 0, 0 },
    { A(0x00), 1u << 15, 1u << 15, 20 },/* against a pop */
};
static const struct snd_step snd_amp_on[] = { { A(0x00), 1u << 13, 1u << 13, 2 } };
static const struct snd_step snd_off[] = {
    { A(0x00), 1u << 13, 0, 2 },        /* the amplifier first */
    { A(0x00), 1u << 15, 0, 0 },
    { A(0x48), 0xf000, 0, 0 },
    { A(0x34), 0xff00, 0, 0 },
    { A(0x24), 1u << 15 | 1u << 4, 0, 0 },
    { A(0x8c), 1u << 9, 0, 0 },
    { A(0x1c), 1u << 11 | 1u << 8, 0, 0 },
    { A(0x00), 1u << 11, 0, 0 },
};
/* Earpiece (Run 252): values read in TWRP while Samsung's driver played through it (docs/SOUND.md).  Same converter, another output; the
 * speaker's amplifier stays off.  Its gain comes last.  8 = -12 dB: full scale is then as loud as the beep that was heard in the test. */
#define EAR_GAIN    8u                  /* 1 to 15, 3 dB each; Samsung's own setting for calls is 10 */
static const struct snd_step ear_path[] = {
    { A(0x00), 1u << 15 | 1u << 13 | 1u << 11, 0, 0 },
    { A(0x5c), 0xff06, 0xee06, 0 },
    { A(0x04), 0x0c01, 0x0c01, 0 },
    { A(0x24), 1u << 12, 1u << 12, 0 },
    { A(0x00), 1u << 4, 1u << 4, 0 },
    { A(0x1c), 1u << 11, 1u << 11, 0 },
    { A(0x1c), 1u << 8, 1u << 8, 0 },
    { A(0x8c), 1u << 9, 1u << 9, 0 },
    { A(0x44), 7u << 13, 1u << 13, 0 }, /* -3 dB, as in the test */
    { A(0x24), 1u << 15, 1u << 15, 0 }, /* left converter */
    { A(0x4c), 0xf000, 0, 0 },
    { A(0x34), 0xff00, 0, 0 },
    { A(0x48), 0xf000, 0, 0 },
    { A(0x38), 0xfffc, 1u << 13, 0 },   /* fed by the left converter only */
    { A(0x24), 0x01b8, 1u << 5, 20 },   /* output for the earpiece, all others off; let it settle */
    { A(0x4c), 0xf000, EAR_GAIN << 12, 0 },
};
static const struct snd_step ear_off[] = {      /* before snd_off */
    { A(0x4c), 0xf000, 0, 2 },
    { A(0x24), 1u << 5, 0, 0 },
    { A(0x38), 0xfffc, 0, 0 },
};
/* Headphones (Run 258): order as in Samsung's driver (hp_pa, switch, mixer, hp_pa_post), values as read in TWRP while it played a clean beep on
 * each side.  Both converters; the amplifier makes its own supply (class G).  The gain comes last and goes first. */
#define HP_GAIN     6u                  /* 1 to 15, 3 dB each; the beep in the test had 3, Samsung's default is 8 */
static const struct snd_step hp_path[] = {
    { A(0x00), 1u << 15 | 1u << 13 | 1u << 11, 0, 0 },
    { A(0x5c), 0xff06, 0xee06, 0 },
    { A(0x04), 0x0c01, 0x0c01, 0 },
    { A(0x24), 1u << 12, 1u << 12, 0 },
    { A(0x00), 1u << 4, 1u << 4, 0 },
    { A(0x1c), 1u << 11, 1u << 11, 0 },
    { A(0x1c), 1u << 8, 1u << 8, 0 },
    { A(0x8c), 1u << 11 | 1u << 9, 1u << 11 | 1u << 9, 0 },     /* data for both converters */
    { A(0x44), 077u << 10, 011u << 10, 0 },     /* -3 dB each, as in the test */
    { A(0x24), 3u << 14, 3u << 14, 0 }, /* both converters */
    { A(0x4c), 0xfff0, 0, 0 },
    { A(0x34), 0xff00, 0, 0 },
    { A(0x48), 0xf000, 0, 0 },
    { A(0x38), 0xfffc, 0, 0 },
    { A(0x0c), 0xff, 0x3c, 0 },         /* the amplifier's supply: voltage */
    { A(0x28), 0x03e0, 0x00c0, 0 },
    { A(0x28), 1u << 15, 1u << 15, 0 }, /* its reference */
    { A(0x00), 1u << 10, 1u << 10, 0 }, /* its supply */
    { A(0x28), 1u << 14, 1u << 14, 0 }, /* its charge pump */
    { A(0x04), 0x000e, 0x000e, 0 },
    { A(0x50), 0xff80, 0x4380, 0 },
    { A(0x54), 0xff80, 0x4380, 30 },
    { A(0x24), 0x01b8, 3u << 7, 0 },    /* outputs for the headphones, all others off */
    { A(0x24), 1u << 6, 1u << 6, 0 },
    { A(0x38), 0xfffc, 1u << 7 | 1u << 2, 0 },  /* left to left, right to right */
    { A(0x28), 3u << 2, 1u << 2, 10 },  /* it measures its own offset */
    { A(0x28), 3u << 12, 3u << 12, 20 },
    { A(0x38), 3u << 10, 3u << 10, 0 },
    { A(0x4c), 0x0ff0, HP_GAIN << 8 | HP_GAIN << 4, 0 },
};
/* Speaker and headphones together, as iOS wants it for ringtones and alarms (Run 259): after hp_path.  The left converter then feeds the speaker, the
 * right one both sides of the headphones, so that each has its own volume.  The speaker's values are those of snd_path; snd_amp_on follows. */
static const struct snd_step both_path[] = {
    { A(0x4c), 0x0ff0, 0, 0 },          /* headphones silent while they change over */
    { A(0x38), 0x03fc, 1u << 6 | 1u << 2, 0 },
    { A(0x24), 1u << 4, 1u << 4, 0 },
    { A(0x34), 0xff00, 1u << 13, 0 },
    { A(0x48), 0xf000, 10u << 12, 0 },
    { A(0x0c), 7u << 11, 0, 0 },
    { A(0x0c), 7u << 8, 7u << 8, 0 },
    { A(0x14), 7u << 13, 7u << 13, 0 },
    { A(0x00), 1u << 11, 1u << 11, 0 },
    { A(0x2c), 0xf000, 1u << 13, 0 },
    { A(0x00), 1u << 14, 0, 0 },
    { A(0x00), 1u << 15, 1u << 15, 20 },
    { A(0x4c), 0x0ff0, HP_GAIN << 8 | HP_GAIN << 4, 0 },
};
static const struct snd_step hp_off[] = {       /* before snd_off */
    { A(0x4c), 0x0ff0, 0, 2 },
    { A(0x38), 3u << 10, 0, 0 },
    { A(0x28), 3u << 12, 0, 10 },
    { A(0x28), 1u << 2, 0, 0 },
    { A(0x38), 0xfffc, 0, 0 },
    { A(0x24), 1u << 6, 0, 0 },
    { A(0x24), 3u << 7, 0, 0 },
    { A(0x28), 1u << 15, 0, 0 },
    { A(0x00), 1u << 10, 0, 0 },
    { A(0x28), 1u << 14, 0, 0 },
    { A(0x04), 0x000e, 0, 0 },
    { A(0x24), 1u << 14, 0, 0 },
    { A(0x8c), 1u << 11, 0, 0 },
};
/* Is something plugged in?  Samsung keeps this small part on all the time; the reset in snd_supply may clear it, so it is set again. */
static const struct snd_step jack_on[] = {
    { G(0x00), 3u << 4, 3u << 4, 0 },
    { G(0x04), 3u << 3, 3u << 3, 0 },
    { A(0x04), 1u, 1u, 0 },
    { A(0x68), 0x07e0, 0x0320, 0 },     /* levels: 2.5 V, 2.1 V; both comparators on */
    { A(0x6c), 3u << 14, 1u << 14, 0 },
    { A(0x00), 1u << 4, 1u << 4, 0 },
};
/* Main microphone (Run 247): values read in TWRP while Samsung's driver recorded a beep (docs/SOUND.md).  The other input heard nothing. */
static const struct snd_step mic_path[] = {
    { A(0x5c), 0xff06, 0xee06, 0 },
    { A(0x04), 0x0c01, 0x0c01, 0 },
    { A(0x08), 3u << 11, 2u << 11, 0 }, /* the microphone's supply: voltage, on */
    { A(0x04), 1u << 9, 1u << 9, 0 },
    { A(0x00), 1u << 4, 1u << 4, 0 },
    { A(0x1c), 1u << 15, 1u << 15, 0 }, /* converter clock, with a reset */
    { A(0x1c), 1u << 14, 1u << 14, 0 },
    { A(0x1c), 1u << 14, 0, 0 },
    { A(0x30), 0xffc0, 0x8400, 0 },     /* main microphone to both converters, nothing else */
    { A(0x3c), 0xc000, 0xc000, 0 },     /* first amplifier: highest */
    { A(0x40), 0xfff0, MIC_GAIN << 10 | MIC_GAIN << 4, 0 },
    { A(0x20), 0xffe8, 0x6640, 0 },     /* amplifiers and converters on */
    { A(0x8c), 1u << 12 | 1u << 10, 1u << 12 | 1u << 10, 100 },     /* data to the main chip; then let it settle */
};
static const struct snd_step mic_off[] = {
    { A(0x8c), 1u << 12 | 1u << 10, 0, 0 },
    { A(0x20), 0x33a8, 0x00a8, 0 },
    { A(0x40), 0xfff0, 0, 0 },
    { A(0x3c), 0xcc00, 0, 0 },
    { A(0x30), 0xffc0, 0, 0 },
    { A(0x1c), 1u << 15, 0, 0 },
    { A(0x04), 1u << 9, 0, 0 },
};
static const struct snd_step snd_base_off[] = {     /* when neither speaker nor microphone is on any more */
    { A(0x00), 1u << 8, 0, 20 },
    { A(0x04), 1u << 12, 0, 0 },
    { G(0x04), 3u, 0, 0 },              /* the crystal stays on: other parts use it */
    { G(0x08), 1u << 4, 0, 0 },         /* G(0) bit 4 stays: the socket for the headphones is watched through it (Run 258) */
};
static const struct snd_step snd_ref_off[] = {      /* and no headset either */
    { A(0x04), 1u << 13, 0, 0 },
    { A(0x04), 1u << 14, 0, 0 },
    { A(0x04), 1u << 15, 0, 0 },
    { A(0x00), 1u << 9, 0, 0 },
};
/* Headset (Run 260; microphone and button tried in TWRP on 28 December with Samsung's driver).  Its microphone needs a supply, and the button is only
 * seen while that is on, so it stays on as long as something is plugged in, playing or not.  The order is that of Samsung's supplies. */
#define HS_MIC_GAIN 40u                 /* as in the test, where speech was clear; 8 dB less than for the phone's own microphone */
static const struct snd_step hs_on[] = {
    { G(0xa4), 0xffff, 0, 0 },
    { A(0x00), 1u << 9, 1u << 9, 1 },
    { A(0x04), 1u << 15, 1u << 15, 1 },
    { A(0x04), 1u << 14, 1u << 14, 1 },
    { A(0x04), 1u << 13, 1u << 13, 0 },
    { A(0x08), 7u << 13, 5u << 13, 2 },
    { A(0x08), 3u << 11, 2u << 11, 0 },
    { A(0x68), 0xfu << 1, 4u << 1, 0 }, /* below this voltage the button counts as pressed */
    { A(0x00), 3u << 6, 1u << 7, 0 },   /* the microphone's supply, not in its saving mode */
};
static const struct snd_step hs_off[] = { { A(0x00), 3u << 6, 0, 0 } };
static const struct snd_step mic_from_hs[] = {      /* both converters listen to the headset ... */
    { A(0x30), 0xffc0, 0x2100, 0 },
    { A(0x3c), 0xcc00, 0x0c00, 0 },
    { A(0x40), 0xfff0, HS_MIC_GAIN << 10 | HS_MIC_GAIN << 4, 0 },
};
static const struct snd_step mic_from_main[] = {    /* ... or to the phone again */
    { A(0x30), 0xffc0, 0x8400, 0 },
    { A(0x3c), 0xcc00, 0xc000, 0 },
    { A(0x40), 0xfff0, MIC_GAIN << 10 | MIC_GAIN << 4, 0 },
};
#define SND_N(t) (sizeof(t) / sizeof((t)[0]))

/* number of steps that did not work; stop = end at the first one */
static uint32_t snd_run(const struct snd_step *s, uint32_t n, int stop)
{
    uint32_t i, k, v = 0, bad = 0;
    for (i = 0; i < n; i++) {
        for (k = 0; k < 3u; k++)
            if (!SND_RD(s[i].reg, &v) && ((v & s[i].mask) == s[i].val ||
                (!SND_WR(s[i].reg, (v & ~(uint32_t)s[i].mask) | s[i].val))))
                break;
        if (k == 3u) {
            bad++;
            if (stop)
                break;
        }
        if (s[i].ms)
            SND_WAIT(s[i].ms);
    }
    return bad;
}

/* 1 kHz, one value for both sides, two in a word; soft at both ends (10 ms) */
static __attribute__((unused)) void snd_tone(volatile uint32_t *out)
{
    const int64_t c2 = 2125724211;      /* 2 cos(w), Q30 */
    int64_t a = 0, b = 74445917, t;     /* sin(0), sin(w): peak 8000, Q16 */
    uint32_t i, half = 0, end = SND_SAMPLES - SND_QUIET;
    for (i = 0; i < SND_SAMPLES; i++) {
        int32_t v = (int32_t)((a + 0x8000) >> 16);
        if (i % 441u == 440u) {         /* exactly 10 waves: start again, so that errors do not add up */
            a = 0;
            b = 74445917;
        } else {
            t = ((c2 * b) >> 30) - a;
            a = b;
            b = t;
        }
        if (i >= end)
            v = 0;
        else if (i < 512u)
            v = v * (int32_t)i / 512;
        else if (end - i < 512u)
            v = v * (int32_t)(end - i) / 512;
        if (i & 1u)
            out[i >> 1] = half | (uint32_t)v << 16;
        else
            half = (uint32_t)v & 0xffffu;
    }
}

/*
 * buf2: the right side, always filled as well (Run 258; the same as the left one unless headphones play); 0 only in tests.
 * iOS's sound (Run 237): a ring that the DMA plays without end.  All counts are samples, one channel, two in a word; the memory is not cached and
 * takes whole words only.  What was played is wiped, so that nothing is heard twice when no more data comes.
 */
/* Full scale from iOS becomes this (Run 239; 16000 in Run 238 was clean but too quiet), with the speaker's gain at +6 dB (step 10, Run 241).
 * That is the default in Samsung's tiny_hw.xml for this phone; not more, because of the speaker. */
#define IOS_PEAK   32767
#define RING_LEN   20480u               /* 0.46 s, 128 blocks of 160 */
#define RING_GAP   2048u                /* silence before the first sound, and after a hole */
#define RING_GAP2  6144u                /* the same while the screen is off or has just come on: iOS is late by up to 0.1 s then (Run 246) */
#define RING_LOW   1536u                /* the two clocks differ a little: below LOW a pair is played twice, above HIGH one is left out */
#define RING_HIGH(r) ((r)->gap + 6144u)
#define RING_ROOM  4096u                /* stays free: played, but maybe not wiped yet */
struct snd_ring { volatile uint32_t *buf, *buf2; uint32_t play, put, lead, dirty, holes, lost, nudged, gap, ended; };        /* ended: iOS stopped by itself, so an empty ring is no gap (Run 261) */

static void ring_reset(struct snd_ring *r, volatile uint32_t *buf, uint32_t gap)
{
    uint32_t i;
    for (i = 0; i < RING_LEN / 2u; i++) {
        buf[i] = 0;
        if (r->buf2)
            r->buf2[i] = 0;
    }
    r->buf = buf;
    r->play = r->dirty = r->holes = r->lost = r->nudged = 0;
    r->put = r->lead = r->gap = gap;
}

/* at = where the DMA reads now */
static void ring_track(struct snd_ring *r, uint32_t at)
{
    uint32_t d, i;
    if (at > RING_LEN)
        return;
    at = at == RING_LEN ? 0 : at & ~1u;
    d = (at + RING_LEN - r->play) % RING_LEN;
    r->dirty += d;
    if (r->dirty > RING_LEN)
        r->dirty = RING_LEN;
    r->play = at;
    if (d >= r->lead) {                 /* everything played */
        r->lead = 0;
        r->put = at;
    } else {
        r->lead -= d;
    }
    for (i = (at + RING_LEN - r->dirty) % RING_LEN; r->dirty; r->dirty -= 2u) {
        r->buf[i >> 1] = 0;
        if (r->buf2)
            r->buf2[i >> 1] = 0;
        i = (i + 2u) % RING_LEN;
    }
}

/* n = even.  The level is limited here, for everybody: full scale becomes IOS_PEAK. */
static uint32_t ring_level(const int16_t *s, uint32_t next)
{
    int32_t a = s[0] * IOS_PEAK / 32768, b = s[next] * IOS_PEAK / 32768;
    return ((uint32_t)a & 0xffffu) | (uint32_t)b << 16;
}
static void ring_pair(struct snd_ring *r, const int16_t *s, uint32_t sides)
{
    r->buf[r->put >> 1] = ring_level(s, sides);
    if (r->buf2)
        r->buf2[r->put >> 1] = ring_level(s + sides - 1u, sides);
    r->put = (r->put + 2u) % RING_LEN;
}
/* n moments with 1 or 2 values each (left, right) */
static int ring_put_sides(struct snd_ring *r, const int16_t *s, uint32_t n, uint32_t sides)
{
    uint32_t i;
    if (!r->lead) {
        if (!r->ended)
            r->holes++;
        r->lead = r->gap;
        r->put = (r->play + r->gap) % RING_LEN;
    }
    r->ended = 0;
    if (n & 1u || r->lead + n + 2u > RING_LEN - RING_ROOM) {
        r->lost++;
        return -1;
    }
    if (n > 2u && r->lead > RING_HIGH(r)) {
        n -= 2u;
        r->nudged++;
    }
    for (i = 0; i < n; i += 2u)
        ring_pair(r, s + i * sides, sides);
    if (n && r->lead < RING_LOW) {
        ring_pair(r, s + (n - 2u) * sides, sides);
        n += 2u;
        r->nudged++;
    }
    r->lead += n;
    return 0;
}
static __attribute__((unused)) int ring_put(struct snd_ring *r, const int16_t *s, uint32_t n) { return ring_put_sides(r, s, n, 1); }

/*
 * Microphone (Run 247): the DMA writes one side into a ring without end, this takes it out.  lag = samples written but not yet taken.
 */
#define REC_LEN    15360u               /* 0.35 s */
#define REC_GAP    5120u                /* collected before the first sample is given: iOS takes up to 4096 at once */
#define REC_HIGH   11264u               /* the clocks differ a little: above HIGH one sample is left out, below LOW one is given twice */
#define REC_LOW    320u
#define REC_ROOM   2048u                /* a reader that is later than this loses what is old */
/* The button of a headset, looked at every 20 ms.  eic: inputs of the power chip, bit 8 plugged in, bit 3 microphone contact pulled to ground.  Plain
 * headphones ground it all the time: only something that was seen released has a microphone and a button.  hold: looks to leave out while the supply
 * settles; a press goes on through them. */
struct hs { volatile uint32_t on, hold, mic; uint32_t raw, same, down; };
static __attribute__((unused)) uint32_t hs_look(struct hs *h, uint32_t eic)
{
    uint32_t b = eic >> 3 & 1u;
    if (!h->on || !(eic & 1u << 8)) {
        h->mic = h->down = h->same = 0;
        return 0;
    }
    if (h->hold) {
        h->hold--;
        h->same = 0;
        return h->down;
    }
    h->same = b == h->raw ? h->same + 1u : 1u;
    h->raw = b;
    if (!b && h->same >= 5u)
        h->mic = 1;
    if (h->mic && h->same >= (b ? 3u : 2u))
        h->down = b;
    return h->down;
}

struct rec_ring { const volatile uint32_t *buf; uint32_t at, lag, flow, holes, lost; };

static __attribute__((unused)) void rec_track(struct rec_ring *r, uint32_t at)
{
    if (at > REC_LEN)
        return;
    at = at == REC_LEN ? 0 : at;
    r->lag += (at + REC_LEN - r->at) % REC_LEN;
    r->at = at;
    if (r->lag > REC_LEN - REC_ROOM) {
        r->lag = REC_GAP;
        r->lost++;
    }
}
static __attribute__((unused)) void rec_get(struct rec_ring *r, int16_t *out, uint32_t n)
{
    uint32_t i, k, take = n;
    if (!r->flow && r->lag >= REC_GAP)
        r->flow = 1;
    if (r->flow && r->lag < n + 1u) {
        r->flow = 0;
        r->holes++;
    }
    if (!r->flow || !n) {
        for (i = 0; i < n; i++)
            out[i] = 0;
        return;
    }
    if (r->lag > REC_HIGH)
        take = n + 1u;
    else if (r->lag - n < REC_LOW)
        take = n - 1u;
    for (i = 0; i < n; i++) {
        k = i < take ? i : take - 1u;
        k = (r->at + REC_LEN - r->lag + k) % REC_LEN;
        out[i] = (int16_t)(r->buf[k >> 1] >> (k & 1u ? 16 : 0));
    }
    r->lag -= take;
}
