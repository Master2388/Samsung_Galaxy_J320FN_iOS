/* Host test of tools/iosbin/j3codec.h: the answers of our sound device to CoreAudio. */
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned text_asked;
static const void *cc_text(unsigned which) { text_asked |= 1u << which; return "text"; }
#include "../tools/iosbin/j3codec.h"
static uint32_t get(uint32_t id, uint32_t what, uint32_t scope, void *to, uint32_t room, uint32_t *n)
{
    struct cc_addr a = { what, scope, 0 };
    return cc_answer(id, &a, room, to, n);
}
int main(void)
{
    static const uint32_t all[] = { CC('c','l','a','s'), CC('b','c','l','s'), CC('s','t','d','v'), CC('c','s','c','p'), CC('o','w','n','d'), CC('s','t','m','#'),
        CC('t','r','a','n'), CC('t','e','r','m'), CC('f','s','i','z'), CC('n','s','r','t'), CC('n','s','r','#'), CC('s','f','m','t'), CC('s','f','m','a'),
        CC('d','c','h','2'), CC('s','r','n','d'), CC('v','d','b','#'), CC('s','a','f','t'), CC('s','a','c','t'), CC('s','c','c','i'), CC('s','s','r','c'), CC('s','s','c','#'), CC('s','l','a','y'), CC('s','d','i','r'), CC('r','s','r','c'),
        CC('h','i','d','n'), CC('u','i','d',' '), CC('l','n','a','m'), CC('l','i','v','n') };
    struct { uint32_t pad, guard0; uint32_t w[16], guard1; } b __attribute__((aligned(8)));
    struct cc_clock c;
    uint32_t i, id, n, m, v;
    double d;
    cc_id.device = 40; cc_id.stream = 41; cc_id.output = 42; cc_id.in_stream = 43; cc_id.input = 44;
    for (id = 40; id < 45; id++)
        for (i = 0; i < sizeof(all) / 4; i++) {
            memset(&b, 0xa5, sizeof(b));
            assert(!get(id, all[i], CC_OUT, 0, 0, &n) && n <= sizeof(b.w));
            assert(!get(id, all[i], CC_OUT, b.w, n, &m) && m == n);     /* the size asked for is enough, and nothing is written beyond it */
            assert(b.guard0 == 0xa5a5a5a5 && b.guard1 == 0xa5a5a5a5);
            assert(n == sizeof(b.w) || ((uint8_t *)b.w)[n] == 0xa5);
            if (n >= 4) assert(get(id, all[i], CC_OUT, b.w, n - 1, &m) == CC_SIZE);
        }
    assert(!get(40, CC('c','l','a','s'), 0, &v, 4, &n) && v == CC('a','d','e','v') && !get(41, CC('c','l','a','s'), 0, &v, 4, &n) && v == CC('a','s','t','r'));
    assert(!get(40, CC('n','s','r','t'), 0, &d, 8, &n) && d == 44100.0 && n == 8);
    assert(!get(41, CC('s','f','m','t'), 0, b.w, 64, &n) && n == 40 && !memcmp(b.w, &d, 8) && b.w[2] == 0x6c70636d && b.w[4] == b.w[6] && b.w[4] == b.w[7] * b.w[8] / 8);
    assert(!get(42, CC('v','d','b','#'), 0, b.w, 64, &n) && n == 16 && (memcpy(&d, b.w, 8), d == -60.0));
    /* iOS refuses the device without an input (Run 233); one stream each way, both when asked for all */
    assert(!get(40, CC('s','t','m','#'), CC_IN, b.w, 64, &n) && n == 4 && b.w[0] == 43 && !get(40, CC('s','t','m','#'), CC_OUT, b.w, 64, &n) && n == 4 && b.w[0] == 41);
    assert(!get(40, CC('s','t','m','#'), CC_GLOBAL, b.w, 64, &n) && n == 8 && b.w[0] == 41 && b.w[1] == 43);
    assert(!get(43, CC('s','d','i','r'), 0, &v, 4, &n) && v == 1 && !get(41, CC('s','d','i','r'), 0, &v, 4, &n) && v == 0);
    assert(!get(40, CC('s','s','c','#'), CC_IN, &v, 4, &n) && v == CC_MIC && !get(40, CC('s','s','r','c'), CC_OUT, &v, 4, &n) && v == CC_SPEAKER);
    assert(!get(44, CC('s','c','c','i'), CC_GLOBAL, &v, 4, &n) && v == CC_MIC && !get(42, CC('s','c','a','i'), CC_GLOBAL, &v, 4, &n) && v == CC_SPEAKER);
    assert(!get(44, CC('c','s','c','p'), 0, &v, 4, &n) && v == CC_IN && !get(40, CC('o','w','n','d'), 0, 0, 0, &n) && n == 16);
    {
        const void *name = 0;
        struct cc_names t = { &v, 4, &name, sizeof(name) };
        assert(!get(40, CC('l','s','c','n'), CC_IN, &t, sizeof(t), &n) && name && n == sizeof(t) && text_asked & 16);
        t.out_size = 1; assert(get(40, CC('l','s','c','n'), CC_IN, &t, sizeof(t), &n) == CC_SIZE);
    }
    assert(!get(40, CC('h','i','d','n'), 0, &v, 4, &n) && v == 0);
    assert(get(99, CC('c','l','a','s'), 0, 0, 0, &n) == CC_OBJECT && get(40, CC('r','t','c','f'), 0, 0, 0, &n) == CC_UNKNOWN);
    assert(cc_settable(CC('n','s','r','t')) && !cc_settable(CC('u','i','d',' ')));
    {   /* start and stop, volume and mute are taken and given back (Run 234: start refused) */
        struct cc_addr s = { CC('g','o','i','n'), CC_GLOBAL, 0 }, u = { CC('u','i','d',' '), CC_GLOBAL, 0 };
        uint32_t one = 1, zero = 0, db = 0xc1f00000u;
        assert(cc_settable(s.what) && !cc_set(40, &s, 4, &one) && !get(40, s.what, CC_GLOBAL, &v, 4, &n) && v == 1);
        assert(!cc_set(40, &s, 4, &zero) && !get(40, s.what, CC_GLOBAL, &v, 4, &n) && v == 0);
        assert(cc_set(40, &s, 2, &one) == CC_SIZE && cc_set(40, &u, 4, &one) == CC_UNKNOWN);
        s.what = CC('v','o','l','d'); s.scope = CC_OUT; assert(!cc_set(40, &s, 4, &db) && !get(40, s.what, CC_OUT, &v, 4, &n) && v == db);
        s.what = CC('m','u','t','e'); assert(cc_out() == CC_SPK && !cc_muted()); assert(!cc_set(40, &s, 4, &one) && !get(40, s.what, CC_OUT, &v, 4, &n) && v == 1 && !get(40, s.what, CC_IN, &v, 4, &n) && v == 0);
        {   /* the output that iOS takes the mute off: 4 speaker, 3 earpiece; anything unclear is the speaker, and all muted is silence */
            uint32_t loud = 0, soft = 0xc1200000u;
            #define PUT(w, e, v) do { struct cc_addr p = { w, CC_OUT, e }; assert(!cc_set(40, &p, 4, v)); } while (0)
            #define MUTE CC('m','u','t','e')
            PUT(MUTE, 0, &zero);
            assert(cc_out() == CC_SPK && !cc_muted());
            PUT(MUTE, 4, &one); assert(cc_out() == CC_SPK && cc_muted());
            PUT(MUTE, 3, &zero); assert(cc_out() == CC_EAR && !cc_muted());
            PUT(CC('v','o','l','d'), 4, &loud); PUT(CC('v','o','l','d'), 3, &soft); assert(cc_volume(cc_out()) == soft && cc_volume(CC_SPK) == loud);
            { struct cc_addr p = { MUTE, CC_OUT, 4 }; assert(!cc_answer(40, &p, 4, &v, &n) && v == 1); p.element = 3; assert(!cc_answer(40, &p, 4, &v, &n) && v == 0); }
            PUT(MUTE, 4, &zero); assert(cc_out() == CC_SPK && !cc_muted() && cc_volume(cc_out()) == loud);
            PUT(MUTE, 3, &one); assert(cc_out() == CC_SPK && !cc_muted());
            PUT(MUTE, 4, &one); PUT(MUTE, 1, &zero); assert(cc_out() == CC_HP && !cc_muted());       /* 1 headphones */
            PUT(CC('v','o','l','d'), 1, &soft); assert(cc_volume(cc_out()) == soft);
            PUT(MUTE, 4, &zero); assert(cc_out() == CC_BOTH && !cc_muted());         /* both, as for ringtones: each with its own volume */
            assert(cc_volume(cc_out()) == loud && cc_volume(CC_HP) == soft); PUT(MUTE, 0, &one); assert(cc_muted()); PUT(MUTE, 0, &zero);
            PUT(MUTE, 4, &one); PUT(MUTE, 1, &one); PUT(MUTE, 3, &zero); assert(cc_out() == CC_EAR); PUT(MUTE, 3, &one); PUT(MUTE, 4, &zero);
            PUT(MUTE, 9, &one); assert(cc_muted()); PUT(MUTE, 9, &zero); assert(!cc_muted());     /* a number that we do not know counts for all, as before */
        }
    }
    assert(!get(40, CC('j','a','c','k'), CC_OUT, &v, 4, &n) && v == 0 && get(40, CC('j','a','c','k'), CC_IN, &v, 4, &n) == CC_UNKNOWN);   /* no headphones */
    {   /* the plug: twice the same, once told; "not known" and a single wrong reading change nothing */
        static const uint8_t read[] = { 0, 0, 1, 0, 2, 1, 2, 1, 1, 1, 2, 2, 0, 1, 0, 0, 0 }, told[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0 };
        struct cc_plug p = { 0, 0 };
        for (i = 0; i < sizeof(read); i++) {
            assert(cc_plug_seen(&p, read[i]) == told[i]);
            assert(!get(40, CC('j','a','c','k'), CC_OUT, &v, 4, &n) && v == (i >= 8 && i < 15));
        }
    }
    {   /* microphone: offset gone, tone stays, both sides the same, no overflow */
        int16_t in[1024]; uint32_t o[1024], k, n; int32_t mean = 0; int lo = 0, hi = 0;
        for (n = 0; n < 20; n++) {
            for (k = 0; k < 1024; k++) in[k] = (int16_t)(500 + (k & 32 ? 1000 : -1000));
            cc_mic(o, in, 1024, &mean);
        }
        for (k = 0; k < 1024; k++) { int v = (int16_t)o[k]; assert((o[k] >> 16) == (o[k] & 0xffff)); if (v < lo) lo = v; if (v > hi) hi = v; }
        assert(abs(hi - 1000) < 20 && abs(lo + 1000) < 20);
        for (n = 0; n < 40; n++) { for (k = 0; k < 1024; k++) in[k] = n & 8 ? 32767 : -32768; cc_mic(o, in, 1024, &mean); assert((int16_t)o[0] == (n & 8 ? 32767 : -32768) || n % 8 || !n); }
    }
    assert(text_asked & 4 && cc_div(1000000007ull * 12345, 12345) == 1000000007ull && cc_div(7, 8) == 0);
    {
        const uint32_t some[3] = { 0, 0x0005fffdu, 0x80000001u };
        int16_t m[3];
        cc_mono(m, some, 3, 32768, 32768); assert(m[0] == 0 && m[1] == 1 && m[2] == -16383);
        {   /* the volume: never above 1, always falling, half of the slider is -10 dB */
            uint32_t k, last = 32769, g;
            union { float f; uint32_t u; } d;
            for (k = 0; k <= 700; k++) { d.f = -(float)k / 10; g = cc_gain(d.u, 0); assert(g <= last && (k >= 579 ? !g : g >= 3270)); last = g; }
            d.f = -30; assert(abs((int)cc_gain(d.u, 0) - 10362) < 3 && !cc_gain(d.u, 1) && !cc_gain(0x7fc00000u, 0) && cc_gain(0, 0) == 32768);
            d.f = 20; assert(cc_gain(d.u, 0) == 32768);
        }
        {
            uint32_t full[1024], k; int16_t o[1024];
            for (k = 0; k < 1024; k++) full[k] = 0x80008000u;
            cc_mono(o, full, 1024, 0, 32768); for (k = 1; k < 1024; k++) assert(o[k] <= o[k - 1] && o[k - 1] - o[k] <= 33); assert(o[1023] == -32768);
            cc_mono(o, full, 1024, 32768, 0); for (k = 1; k < 1024; k++) assert(o[k] >= o[k - 1]);
        }
        {   /* headphones: both sides kept apart, never louder than the samples, half of the slider -15 dB, no jump */
            uint32_t s[512], k, g, last = 32769; int16_t o[1024];
            union { float f; uint32_t u; } d;
            for (k = 0; k <= 700; k++) { d.f = -(float)k / 10; g = cc_gain_to(d.u, 0, CC_HP); assert(g <= last && g <= cc_gain(d.u, 0) && (k >= 579 ? !g : g >= 1036)); last = g; }
            d.f = -30; assert(abs((int)cc_gain_to(d.u, 0, CC_HP) - 5827) < 5 && cc_gain_to(0, 0, CC_HP) == 32768 && !cc_gain_to(0, 1, CC_HP));
            for (k = 0; k < 512; k++) s[k] = 0x80007fffu;
            assert(cc_stereo(o, s, 512, 0, 32768) == 32768 && o[1022] == 32767 && o[1023] == -32768);
            for (k = 1; k < 512; k++) assert(o[2 * k] >= o[2 * k - 2] && o[2 * k] - o[2 * k - 2] <= 65 && o[2 * k + 1] <= o[2 * k - 1]);
            assert(!cc_stereo(o, s, 512, 32768, 0) && !o[1022] && !o[1023] && !o[128]);
            {   /* together: the speaker's samples untouched, the headphones' never above the music's */
                int16_t m[512];
                for (k = 0; k < 512; k++) { s[k] = 0x80008000u; m[k] = (int16_t)k; }
                assert(cc_pair(o, m, s, 512, 0, 32768) == 32768 && o[1022] == 511 && o[1023] == -32768 && o[100] == 50);
                assert(!cc_pair(o, m, s, 512, 32768, 0) && !o[1023] && o[1022] == 511);
            }
            for (k = 0; k < 512; k++) s[k] = 1000;
            cc_stereo(o, s, 512, 32768, 32768); assert(o[500] == 1000 && !o[501]);
        }
        {   /* the limit: quiet sound twice as loud, loud sound never over full scale, back up slowly */
            uint32_t s[1024], k, n, room = CC_ROOM, g = 0; int16_t o[1024];
            for (k = 0; k < 1024; k++) s[k] = k & 32 ? 0x3e803e80u : 0xc180c180u;
            for (n = 0; n < 2; n++) g = cc_mono(o, s, 1024, g, cc_limit(&room, s, 1024, 32768));
            assert(g == 65536 && room == CC_ROOM && o[40] == 32000 && o[1000] == 32000 && o[0] == -32000);
            for (k = 0; k < 1024; k++) s[k] = k & 32 ? 0x7fff7fffu : 0x80018001u;
            g = cc_mono(o, s, 1024, g, cc_limit(&room, s, 1024, 32768));
            assert(g <= 32768 && g >= 32760 && o[1000] > 32700 && o[1000] <= 32767 && o[1023] > 32700);
            for (k = 0; k < 1024; k++) s[k] = 0x01000100u;
            for (n = 0; room < CC_ROOM; n++) { uint32_t was = g; g = cc_mono(o, s, 1024, g, cc_limit(&room, s, 1024, 32768)); assert(g >= was && n < 40); }
            assert(n > 20 && g == 65536 && o[1023] == 512);
            for (k = 0; k < 1024; k++) s[k] = 0x7fff7fffu;
            g = cc_limit(&room, s, 1024, 3277); assert(g == 6554 && room == CC_ROOM);       /* low volume: always twice */
            for (k = 0; k < 1024; k++) s[k] = 0x80008000u;
            g = cc_limit(&room, s, 1024, 32768); assert(g <= 32768 && !cc_limit(&room, s, 1024, 0));
        }
        assert(cc_loudest(some, 1) == 0 && cc_loudest(some, 2) == 5 && cc_loudest(some, 3) == 32768 && cc_loudest(some, 0) == 0);
    }
    cc_clock_start(&c, 1000, 125, 3);   /* 24 MHz */
    assert(c.ticks == 6000000);
    cc_clock_go(&c, 500); assert(!c.periods);                                           /* never back */
    cc_clock_go(&c, 1000 + 6000000ull * 7 + 5); assert(c.periods == 7 && c.at == 1000 + 6000000ull * 7);
    puts("codec ok");
    return 0;
}
