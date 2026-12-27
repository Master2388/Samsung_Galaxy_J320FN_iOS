/* Host test of tools/xnushim_j3/sound.h: the steps end at the registers read in TWRP while Samsung's driver played (docs/SOUND.md). */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t reg[0x1000 / 4], fail_at = ~0u, writes, waited, amp_early;
static int SND_RD(uint32_t r, uint32_t *v) { assert(r < 0x1000 && !(r & 3)); *v = reg[r / 4]; return 0; }
static int SND_WR(uint32_t r, uint32_t v)
{
    assert(v <= 0xffff);
    writes++;
    if (r == fail_at) return -1;
    if (r == 0x600 && v & 1u << 13 && !(v & 1u << 11 && (reg[0x614 / 4] >> 13) == 7)) amp_early = 1;  /* never without the voltage limit */
    reg[r / 4] = v;
    return 0;
}
static void SND_WAIT(uint32_t ms) { waited += ms; }
#include "../tools/xnushim_j3/sound.h"
int main(void)
{
    static const uint16_t twrp[][3] = {         /* register, value read, bits that belong to playing */
        { 0x00, 0xab10, 0xeb10 }, { 0x04, 0xfc81, 0xfc01 }, { 0x08, 0xb400, 0xe000 }, { 0x0c, 0x473c, 0x3f00 }, { 0x14, 0xe000, 0xe000 },
        { 0x1c, 0x0900, 0x0900 }, { 0x24, 0x9050, 0x9190 }, { 0x2c, 0x2000, 0xf000 }, { 0x34, 0x2000, 0xff00 }, { 0x44, 0x4800, 0xe000 },
        { 0x48, 0xa000, 0xf000 /* 8 in TWRP; 10 since Run 241, Samsung's default */ }, { 0x5c, 0xee1e, 0xff06 }, { 0x8c, 0x2200, 0x0200 } };
    static uint32_t pcm[SND_SAMPLES / 2];
    uint32_t i, before[0x1000 / 4], start;
    for (start = 0; start < 2; start++) {
        for (i = 0; i < 0x400; i++) reg[i] = start ? 0xffff : 0;
        reg[0x600 / 4] &= ~(1u << 13);
        memcpy(before, reg, sizeof(reg));
        assert(!snd_run(snd_supply, SND_N(snd_supply), 1) && !snd_run(snd_path, SND_N(snd_path), 1));
        assert(!(reg[0x600 / 4] & 1u << 13));
        assert(!snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !amp_early);
        for (i = 0; i < sizeof(twrp) / sizeof(twrp[0]); i++)
            assert((reg[(0x600 + twrp[i][0]) / 4] & twrp[i][2]) == (twrp[i][1] & twrp[i][2]));
        assert(!(reg[0x80c / 4] & 0xe00) && reg[0x8a4 / 4] == 0);
        assert(!snd_run(snd_off, SND_N(snd_off), 0) && !snd_run(snd_base_off, SND_N(snd_base_off), 0) && !snd_run(snd_ref_off, SND_N(snd_ref_off), 0));
        assert(!(reg[0x600 / 4] & 0xab00) && !(reg[0x604 / 4] & 0xf000) && reg[0x800 / 4] & 0x10 && !(reg[0x804 / 4] & 3) && !(reg[0x808 / 4] & 0x10));
        assert((reg[0x808 / 4] & ~0x10u) == (before[0x808 / 4] & ~0x10u) && (reg[0x800 / 4] & ~0x10u) == (before[0x800 / 4] & ~0x10u));
    }
    memset(reg, 0, sizeof(reg));                /* a step that fails stops switching on, but not switching off */
    fail_at = 0x614; assert(snd_run(snd_path, SND_N(snd_path), 1) == 1 && !(reg[0x600 / 4] & 1u << 15));
    reg[0x600 / 4] = 0xffff; fail_at = 0x648; reg[0x648 / 4] = 0xffff;
    assert(snd_run(snd_off, SND_N(snd_off), 0) + snd_run(snd_base_off, SND_N(snd_base_off), 0) + snd_run(snd_ref_off, SND_N(snd_ref_off), 0) == 1 && !(reg[0x600 / 4] & 0xab00));
    fail_at = ~0u;
    {   /* microphone: the values read in TWRP, alone and while the speaker plays; switching it off leaves the speaker's bits as they were */
        static const uint16_t mic[][3] = { { 0x00, 0x0b10, 0x0310 }, { 0x04, 0xfe81, 0xfe01 }, { 0x08, 0xb400, 0xf800 }, { 0x1c, 0x8000, 0xc000 }, { 0x20, 0x6640, 0xffe8 },
            { 0x30, 0x8400, 0xffc0 }, { 0x3c, 0xc000, 0xc000 }, { 0x5c, 0xee1e, 0xff06 }, { 0x8c, 0x3400, 0x1400 } };
        uint32_t with, was[0x400];
        for (with = 0; with < 2; with++) {
            memset(reg, with ? 0 : 0xff, sizeof(reg));
            for (i = 0; i < 0x400; i++) reg[i] &= 0xffff;
            assert(!snd_run(snd_supply, SND_N(snd_supply), 1) && (!with || !snd_run(snd_path, SND_N(snd_path), 1)));
            memcpy(was, reg, sizeof(reg));
            assert(!snd_run(mic_path, SND_N(mic_path), 1));
            for (i = 0; i < sizeof(mic) / sizeof(mic[0]); i++) assert((reg[(0x600 + mic[i][0]) / 4] & mic[i][2]) == (mic[i][1] & mic[i][2]));
            assert(reg[0x640 / 4] >> 10 == MIC_GAIN && (reg[0x640 / 4] >> 4 & 63) == MIC_GAIN);
            assert(!snd_run(mic_off, SND_N(mic_off), 0) && !(reg[0x604 / 4] & 1u << 9) && (reg[0x620 / 4] & 0xa8) == 0xa8 && !(reg[0x61c / 4] & 1u << 15));
            if (with) for (i = 0; i < sizeof(twrp) / sizeof(twrp[0]); i++) assert(((reg[(0x600 + twrp[i][0]) / 4] ^ was[(0x600 + twrp[i][0]) / 4]) & twrp[i][2]) == 0);
        }
    }
    {   /* earpiece: the values read in TWRP, from nothing and straight after the speaker; amplifier off; the way back to the speaker and to nothing */
        static const uint16_t ear[][3] = { { 0x00, 0x0310, 0xa810 }, { 0x04, 0xfc81, 0xfc01 }, { 0x1c, 0x0900, 0x0900 }, { 0x24, 0x9060, 0x91b8 }, { 0x34, 0, 0xff00 },
            { 0x38, 0x2000, 0xfffc }, { 0x44, 0x2800, 0xe000 }, { 0x48, 0, 0xf000 }, { 0x4c, EAR_GAIN << 12, 0xf000 }, { 0x5c, 0xee1e, 0xff06 }, { 0x8c, 0x2200, 0x0200 } };
        uint32_t with;
        assert(EAR_GAIN <= 10);                 /* not louder than Samsung */
        for (with = 0; with < 2; with++) {
            memset(reg, 0, sizeof(reg));
            assert(!snd_run(snd_supply, SND_N(snd_supply), 1));
            if (with) assert(!snd_run(snd_path, SND_N(snd_path), 1) && !snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !snd_run(snd_off, SND_N(snd_off), 0));
            assert(!snd_run(ear_path, SND_N(ear_path), 1));
            for (i = 0; i < sizeof(ear) / sizeof(ear[0]); i++) assert((reg[(0x600 + ear[i][0]) / 4] & ear[i][2]) == (ear[i][1] & ear[i][2]));
            assert(!snd_run(ear_off, SND_N(ear_off), 0) && !snd_run(snd_off, SND_N(snd_off), 0) && !(reg[0x624 / 4] & 0x81b8) && !reg[0x64c / 4] && !reg[0x638 / 4]);
            assert(!snd_run(snd_path, SND_N(snd_path), 1) && !snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !amp_early);
            for (i = 0; i < sizeof(twrp) / sizeof(twrp[0]); i++) assert((reg[(0x600 + twrp[i][0]) / 4] & twrp[i][2]) == (twrp[i][1] & twrp[i][2]));
        }
    }
    {   /* headphones: the values read in TWRP on both sides, from nothing, after the speaker and after the earpiece; the way back; the socket's part stays on */
        static const uint16_t hp[][3] = { { 0x00, 0x0790, 0xaf10 }, { 0x04, 0xfc8f, 0xfc0f }, { 0x0c, 0x6d3c, 0x00ff }, { 0x1c, 0x0900, 0x0900 }, { 0x24, 0xd1c0, 0xd1f8 },
            { 0x28, 0xf0c4, 0xf3ec }, { 0x34, 0, 0xff00 }, { 0x38, 0x0c84, 0xfffc }, { 0x44, 0x2400, 0xfc00 }, { 0x48, 0, 0xf000 }, { 0x4c, HP_GAIN << 8 | HP_GAIN << 4, 0xfff0 },
            { 0x50, 0x4380, 0xff80 }, { 0x54, 0x4380, 0xff80 }, { 0x5c, 0xee1e, 0xff06 }, { 0x8c, 0x2a00, 0x0a00 } };
        uint32_t with, k;
        assert(HP_GAIN >= 3 && HP_GAIN <= 8);   /* not louder than Samsung's default */
        assert(hp_path[SND_N(hp_path) - 1].reg == 0x64c && hp_off[0].reg == 0x64c);
        for (with = 0; with < 3; with++) {
            memset(reg, 0, sizeof(reg));
            assert(!snd_run(snd_supply, SND_N(snd_supply), 1) && !snd_run(jack_on, SND_N(jack_on), 1));
            if (with == 1) assert(!snd_run(snd_path, SND_N(snd_path), 1) && !snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !snd_run(snd_off, SND_N(snd_off), 0));
            if (with == 2) assert(!snd_run(ear_path, SND_N(ear_path), 1) && !snd_run(ear_off, SND_N(ear_off), 0) && !snd_run(snd_off, SND_N(snd_off), 0));
            for (k = 0; k < SND_N(hp_path); k++) {      /* no gain before everything else is on */
                assert(!(reg[0x64c / 4] & 0x0ff0) && !snd_run(hp_path + k, 1, 1));
            }
            for (i = 0; i < sizeof(hp) / sizeof(hp[0]); i++) assert((reg[(0x600 + hp[i][0]) / 4] & hp[i][2]) == (hp[i][1] & hp[i][2]));
            k = writes; assert(!snd_run(jack_on, SND_N(jack_on), 1) && k == writes);    /* looking at the socket changes nothing while it plays */
            assert(!snd_run(hp_off, SND_N(hp_off), 0) && !snd_run(snd_off, SND_N(snd_off), 0));
            assert(!(reg[0x624 / 4] & 0xc1f8) && !(reg[0x628 / 4] & 0xf004) && !reg[0x64c / 4] && !(reg[0x638 / 4] & 0xfffc) && !(reg[0x600 / 4] & 0xac00) && !(reg[0x604 / 4] & 0xe));
            /* both together: the speaker as alone, the headphones from the right converter only and silent until the end; then off, all of it */
            assert(!snd_run(hp_path, SND_N(hp_path) - 1, 1));
            for (k = 0; k < SND_N(both_path); k++) assert(!(reg[0x64c / 4] & 0x0ff0) && !snd_run(both_path + k, 1, 1));
            assert(!snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !amp_early && reg[0x600 / 4] & 1u << 13);
            for (i = 0; i < sizeof(hp) / sizeof(hp[0]); i++) if (hp[i][0] != 0x00 && hp[i][0] != 0x24 && hp[i][0] != 0x34 && hp[i][0] != 0x38 && hp[i][0] != 0x48)
                assert((reg[(0x600 + hp[i][0]) / 4] & hp[i][2]) == (hp[i][1] & hp[i][2]));
            assert((reg[0x624 / 4] & 0xd1f8) == 0xd1d0 && (reg[0x638 / 4] & 0xfffc) == 0x0c44 && (reg[0x600 / 4] & 0xef10) == 0xaf10);
            for (i = 0; i < sizeof(twrp) / sizeof(twrp[0]); i++) if (twrp[i][0] != 0x24 && twrp[i][0] != 0x44 && twrp[i][0] != 0x00)
                assert((reg[(0x600 + twrp[i][0]) / 4] & twrp[i][2]) == (twrp[i][1] & twrp[i][2]));
            assert(!snd_run(hp_off, SND_N(hp_off), 0) && !snd_run(snd_off, SND_N(snd_off), 0));
            assert(!(reg[0x624 / 4] & 0xc1f8) && !reg[0x64c / 4] && !(reg[0x638 / 4] & 0xfffc) && !(reg[0x634 / 4] & 0xff00) && !(reg[0x648 / 4] & 0xf000) && !(reg[0x600 / 4] & 0xac00));
            assert(!snd_run(snd_path, SND_N(snd_path), 1) && !snd_run(snd_amp_on, SND_N(snd_amp_on), 1) && !amp_early);
            for (i = 0; i < sizeof(twrp) / sizeof(twrp[0]); i++) assert((reg[(0x600 + twrp[i][0]) / 4] & twrp[i][2]) == (twrp[i][1] & twrp[i][2]));
            assert(!snd_run(snd_off, SND_N(snd_off), 0) && !snd_run(snd_base_off, SND_N(snd_base_off), 0) && !snd_run(snd_ref_off, SND_N(snd_ref_off), 0));
            k = writes; assert(!snd_run(jack_on, SND_N(jack_on), 1) && k == writes);    /* switched off: the socket is still watched */
        }
    }
    {   /* headset: its microphone's supply survives the end of a sound, everything goes off without it; the microphone paths, both ways */
        uint32_t k, base = 0;
        struct hs h = { 0 };
        memset(reg, 0, sizeof(reg));
        assert(!snd_run(snd_supply, SND_N(snd_supply), 1) && !snd_run(hs_on, SND_N(hs_on), 1) && !snd_run(jack_on, SND_N(jack_on), 1));
        assert((reg[0x668 / 4] & 0x07fe) == 0x0328 && (reg[0x600 / 4] & 0xc0) == 0x80);
        assert(!snd_run(hp_path, SND_N(hp_path), 1) && (reg[0x600 / 4] & 0xc0) == 0x80 && !snd_run(hp_off, SND_N(hp_off), 0) && !snd_run(snd_off, SND_N(snd_off), 0));
        assert(!snd_run(snd_base_off, SND_N(snd_base_off), 0) && (reg[0x600 / 4] & 0x0280) == 0x0280 && (reg[0x604 / 4] & 0xe000) == 0xe000 && (reg[0x608 / 4] & 0xf800) == 0xb000);
        k = writes; assert(!snd_run(hs_on, SND_N(hs_on), 1) && k == writes);
        for (base = 0; base < 2; base++) {
            assert(!snd_run(mic_path, SND_N(mic_path) - 1, 1) && !snd_run(mic_from_hs, SND_N(mic_from_hs), 1) && !snd_run(mic_path + SND_N(mic_path) - 1, 1, 1));
            assert((reg[0x630 / 4] & 0xffc0) == 0x2100 && (reg[0x63c / 4] & 0xcc00) == 0x0c00 && (reg[0x620 / 4] & 0xffe8) == 0x6640 && (reg[0x640 / 4] & 0xfff0) == 0xa280);
            if (base) {
                assert(!snd_run(mic_from_main, SND_N(mic_from_main), 1) && (reg[0x630 / 4] & 0xffc0) == 0x8400 && (reg[0x63c / 4] & 0xcc00) == 0xc000);
                assert((reg[0x640 / 4] & 0xfff0) == (MIC_GAIN << 10 | MIC_GAIN << 4));
            }
            assert(!snd_run(mic_off, SND_N(mic_off), 0) && !(reg[0x630 / 4] & 0xffc0) && !(reg[0x63c / 4] & 0xcc00) && !(reg[0x620 / 4] & 0x3300));
        }
        assert(!snd_run(hs_off, SND_N(hs_off), 0) && !snd_run(snd_ref_off, SND_N(snd_ref_off), 0) && !(reg[0x600 / 4] & 0x03c0) && !(reg[0x604 / 4] & 0xf000));
        /* the button.  Without the supply nothing counts; plain headphones, always grounded, never press */
        for (k = 0; k < 50; k++) assert(!hs_look(&h, 0x108));
        h.on = 1; h.hold = 25;
        for (k = 0; k < 500; k++) assert(!hs_look(&h, 0x108) && !h.mic);
        for (k = 0; k < 5; k++) assert(!hs_look(&h, 0x100));
        assert(h.mic);
        assert(!hs_look(&h, 0x108) && !hs_look(&h, 0x100) && !hs_look(&h, 0x108) && !hs_look(&h, 0x108) && hs_look(&h, 0x108));    /* a single wrong look is no press */
        assert(hs_look(&h, 0x100) && hs_look(&h, 0x108) && hs_look(&h, 0x100) && !hs_look(&h, 0x100));
        for (k = 0; k < 3; k++) hs_look(&h, 0x108);
        for (h.hold = 5, k = 0; k < 5; k++) assert(hs_look(&h, 0x100));         /* a sound starts while it is held: no double press */
        assert(hs_look(&h, 0x108) && hs_look(&h, 0x108));
        assert(!hs_look(&h, 0x008) && !h.mic && !hs_look(&h, 0x108) && !hs_look(&h, 0x108) && !hs_look(&h, 0x108) && !hs_look(&h, 0x108));  /* pulled out: released at once */
    }
    {   /* its ring: a reader with pieces of 1024 or 4096 and a clock that differs by up to 0.02 % gets every sample in order */
        static uint32_t mem[REC_LEN / 2];
        int ppm; uint32_t piece, k, t;
        for (piece = 1024; piece <= 4096; piece *= 4) for (ppm = -200; ppm <= 200; ppm += 50) {
            struct rec_ring r = { .buf = mem };
            uint32_t made = 0, jumps = 0, heard = 0; int last = 0; double due = 0;
            for (t = 0; t < 4000; t++) {
                for (due += piece * (1 + ppm / 1e6); due >= 160; due -= 160)
                    for (k = 0; k < 160; k++, made++) {
                        uint32_t p = made % REC_LEN, v = 1 + made % 30000;
                        mem[p / 2] = p & 1 ? (mem[p / 2] & 0xffff) | v << 16 : (mem[p / 2] & 0xffff0000u) | v;
                    }
                rec_track(&r, made % REC_LEN);
                for (k = 0; k < piece; k += 1024) {
                    int16_t o[1024]; uint32_t i;
                    rec_get(&r, o, 1024);
                    for (i = 0; i < 1024; i++) {
                        if (!o[i]) { assert(!heard); continue; }
                        if (heard && o[i] != last % 30000 + 1) { jumps++; assert(o[i] == last || o[i] == (last + 1) % 30000 + 1); }
                        last = o[i]; heard++;
                    }
                }
            }
            assert(!r.holes && !r.lost && heard > 3900u * piece && jumps <= 4000u * piece / 400);
            r.lag = 100; { int16_t o[1024]; rec_get(&r, o, 1024); assert(r.holes == 1 && !o[0] && !o[1023]); }
            r.lag = REC_LEN - REC_ROOM; rec_track(&r, (r.at + 100) % REC_LEN); assert(r.lost == 1 && r.lag == REC_GAP);
            k = r.at; rec_track(&r, REC_LEN + 5); assert(r.at == k);
        }
    }
    snd_tone(pcm);
    for (i = 0; i < SND_SAMPLES; i++) {
        int s = (int16_t)(pcm[i / 2] >> (i & 1 ? 16 : 0));
        assert(abs(s) <= SND_PEAK + 2);
        if (i >= 512 && i < SND_SAMPLES - SND_QUIET - 512) assert(fabs(s - SND_PEAK * sin(2 * M_PI * i / 44.1)) < 4);
        if (i >= SND_SAMPLES - SND_QUIET || !i) assert(!s);
    }
    assert(SND_SAMPLES % 160 == 0 && SND_QUIET >= 480 && SND_SAMPLES * 2 <= 0x10000);
    {   /* the ring: pieces of 1024 every 1024 samples, with clocks that differ by up to 0.2 %; every sample is played once, in order, then silence */
        static volatile uint32_t mem[RING_LEN / 2];
        struct snd_ring r = { 0 };
        int ppm, pass;
        for (ppm = -2000; ppm <= 1000; ppm += 250) {
            int16_t in[1024];
            uint32_t t, at = 0, sent = 0, jumps = 0, heard = 0;
            double due = 0;
            int last = 0;
            ring_reset(&r, mem, RING_GAP);
            for (t = 0; t < 4000; t++) {
                uint32_t k;
                if (t < 3900) {
                    for (k = 0; k < 1024; k++) in[k] = (int16_t)(1000 + (sent + k) % 30000);
                    assert(!ring_put(&r, in, 1024)); sent += 1024;
                }
                for (due += 1024.0 * (1 + ppm / 1e6); due >= 160; due -= 160) {        /* the DMA takes blocks of 160 */
                    for (k = 0; k < 160; k++, at = (at + 1) % RING_LEN) {
                        int v = (int16_t)(mem[at / 2] >> (at & 1 ? 16 : 0));
                        assert(v <= IOS_PEAK);
                        if (v) { heard++; if (last && v != last && v != last + 1 && v > IOS_PEAK / 28) jumps++; last = v; }
                        else if (t < 3890 && heard) assert(!"hole");
                        if (t > 3960) assert(!v);
                    }
                }
                ring_track(&r, at);
                assert(r.lead <= RING_LEN - RING_ROOM && r.put % 2 == 0);
            }
            assert(!r.holes && !r.lost && heard > 3890u * 1024u && jumps <= r.nudged);
            assert(ppm > -2000 && ppm < 500 ? 1 : r.nudged > 0);     /* small differences stay inside the band */
        }
        for (pass = 0; pass < 4; pass++) {      /* iOS is late once: 0.09 s make a hole with the small reserve, 0.13 s none with the big one, also with pieces of 4096 */
            static int16_t in[4096];
            uint32_t big = pass > 1, piece = pass == 3 ? 4096u : 1024u, late = !pass ? 1764u : pass == 1 ? 3969u : 5733u, at = 0, t, k;
            for (k = 0; k < 4096; k++) in[k] = 5000;
            ring_reset(&r, mem, big ? RING_GAP2 : RING_GAP);
            for (t = 0; t < 400; t++) {
                for (k = 0; k < piece; k += 1024) assert(!ring_put(&r, in + k, 1024));
                assert(r.lead <= RING_LEN - RING_ROOM);
                at = (at + piece + (t == 50 ? late : 0)) % RING_LEN;
                ring_track(&r, at);
            }
            assert(!r.lost && r.holes == (pass == 1));
        }
        {   /* two sides: each in its own ring, in step, also when a pair is left out or played twice; one side goes to both */
            static volatile uint32_t right[RING_LEN / 2];
            for (ppm = -1500; ppm <= 1500; ppm += 500) {
                uint32_t t, k, at = 0, sent = 0, heard = 0;
                double due = 0;
                r.buf2 = right; ring_reset(&r, mem, RING_GAP);
                for (t = 0; t < 3000; t++) {
                    int16_t in[1024];
                    for (k = 0; k < 512; k++) { in[2 * k] = (int16_t)(100 + (sent + k) % 15000); in[2 * k + 1] = (int16_t)(-2 * in[2 * k]); }
                    assert(!ring_put_sides(&r, in, 512, 2)); sent += 512;
                    for (due += 512.0 * (1 + ppm / 1e6); due >= 160; due -= 160)
                        for (k = 0; k < 160; k++, at = (at + 1) % RING_LEN) {
                            int l = (int16_t)(mem[at / 2] >> (at & 1 ? 16 : 0)), q = (int16_t)(right[at / 2] >> (at & 1 ? 16 : 0));
                            assert(abs(q + 2 * l) <= 2 && (!heard || l));
                            if (l) heard++;
                        }
                    ring_track(&r, at);
                }
                assert(!r.holes && !r.lost && heard > 2900 * 512);
            }
            { int16_t in[4] = { 1000, 2000, 3000, 4000 }; uint32_t k = r.put; assert(!ring_put(&r, in, 4) && mem[k / 2] == right[k / 2] && mem[k / 2]); }
            r.buf2 = 0;
        }
        {   /* a second sound after the first one has ended: no gap; the same without an end: one */
            int16_t in[64] = { 0 }; uint32_t k;
            for (k = 0; k < 2; k++) {
                ring_reset(&r, mem, RING_GAP); r.holes = 0;
                assert(!ring_put(&r, in, 64)); r.ended = !k;
                ring_track(&r, r.lead + 100u); assert(!r.lead);
                assert(!ring_put(&r, in, 64) && r.holes == k && !r.ended);
            }
            r.holes = 0;
        }
        ring_reset(&r, mem, RING_GAP);          /* nobody plays: full, not overwritten */
        { int16_t in[1024]; for (pass = 0; pass < 1024; pass++) in[pass] = -32768; for (pass = 0; pass < 20; pass++) (void)ring_put(&r, in, 1024); }
        assert(r.lost && (int16_t)mem[RING_GAP / 2] == -IOS_PEAK && !mem[0]);
        ring_track(&r, RING_LEN + 5); assert(!r.play);          /* nonsense from the chip changes nothing */
        ring_track(&r, r.put); assert(!r.lead && !mem[RING_GAP / 2]);
        { int16_t in[2] = { 100, -100 }; assert(!ring_put(&r, in, 2) && r.holes == 1 && ring_put(&r, in, 1)); }
    }
    puts("sound ok");
    return 0;
}
