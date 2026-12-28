/* /usr/lib/libj3wifid.dylib, loaded by wifid and, since Run 197, by Settings (tools/iosbin/patch_sb_probe.py adds the load command).
 * identityservicesd and profiled are switched off on this port.  IDSDaemonController and MCProfileConnection then connect
 * again and again without a pause: in Run 194 wifid used most of a core for that, was ended after about a minute, and never
 * asked our driver anything.  Same cure as for SpringBoard since Run 138 (j3probe.c): do not connect.
 * Settings did the same from its Wi-Fi page on in Run 196: one core busy until the phone was switched off.
 * Since Run 200 also: Wi-Fi passwords in memory when the keychain fails, and why a join ends (wifipass.h).
 * Since Run 205 Safari and Notes load it too: no connecting to those services, at most 2 s of waiting for accountsd, and the log.
 * Since Run 206 also accountsd, which was busy all the time in Run 205: only the hooks against connecting, and the log.
 * Since Run 208 also geod, which fetches the map tiles: every second for three minutes, with the Wi-Fi and storage counters.
 * Since Run 211 also Maps; in Maps and geod map tiles over 500 KB are no longer thrown away (big_tile).
 * Since Run 216 geod fetches nine files at once instead of three (more_hook), and Maps' log says how long its work on tiles takes.
 * Since Run 243 Notes is told that there is no Touch ID (touch_hook); it asked again and again and stood still in Run 242.
 * Since Run 207 it also writes why Safari or Notes ends: the uncaught exception's name and reason, or the signal, with addresses.
 * Also writes where the threads are to /var/log/j3wifid.log (Settings: /var/mobile/Library/Logs/j3settings.log), every 10 s for five minutes: addresses only, no names. */
typedef signed char BOOL;
typedef void *id, *SEL, *Class, *Method;
typedef void (*IMP)(void);
extern Class objc_getClass(const char *);
extern SEL sel_registerName(const char *);
extern Method class_getInstanceMethod(Class, SEL);
extern IMP method_setImplementation(Method, IMP);
extern IMP method_getImplementation(Method);
extern Class object_getClass(void *);
extern int open(const char *, int, ...);
extern long write(int, const void *, unsigned long);
extern int usleep(unsigned);
extern void *dlsym(void *, const char *);
extern unsigned mach_task_self_;
extern int gettimeofday(void *, void *);

static int out = -1;
static void put(const char *s)
{
    unsigned long n = 0;
    while (s[n])
        n++;
    if (out >= 0)
        (void)write(out, s, n);
}
static void hex(unsigned v)
{
    char b[12] = " 0x";
    int i;
    for (i = 0; i < 8; i++)
        b[3 + i] = "0123456789abcdef"[v >> (28 - 4 * i) & 15];
    b[11] = 0;
    put(b);
}

static int same(const char *a, const char *b);
#include "softpic.h"
#include "heicpic.h"
unsigned __udivsi3(unsigned n, unsigned d);
unsigned __udivsi3(unsigned n, unsigned d) { return sp_div(n, d); }        /* the compiler calls this for every division */
static unsigned skipped[4];
static int is_settings;     /* only the note about why it ended (Run 271) */
static int is_app, is_accounts, is_geo, is_maps, is_memo, is_music;        /* Safari or Notes; accountsd; geod */
static void no_mc(id self, SEL cmd) { (void)self; (void)cmd; skipped[0]++; }
static void no_mc_pub(id self, SEL cmd) { (void)self; (void)cmd; skipped[1]++; }
static void no_ids(id self, SEL cmd, BOOL launch, id services, id commands, unsigned caps)
{
    (void)self; (void)cmd; (void)launch; (void)services; (void)commands; (void)caps;
    skipped[2]++;
}
static void no_ids_wait(id self, SEL cmd) { (void)self; (void)cmd; skipped[3]++; }

/* Accounts.framework waits for accountsd without a time limit (it ignores its own argument); Setup hung on that in Run 138. */
static long (*p_sem_wait)(void *, unsigned long long);
static unsigned long long (*p_time)(unsigned long long, long long);
static unsigned waits[2];                               /* asked, ended by the time limit */
static void ac_wait(id self, SEL cmd, id sem, unsigned timeout)
{
    (void)self; (void)cmd; (void)timeout;
    __sync_fetch_and_add(&waits[0], 1);
    if (p_sem_wait(sem, p_time(0, 2000000000LL)))
        __sync_fetch_and_add(&waits[1], 1);
}
static void accounts_hook(void)
{
    static int done;
    Class c = done ? 0 : objc_getClass("ACDispatchCerberus");
    Method m = c ? class_getInstanceMethod(object_getClass(c), sel_registerName("waitOnSemaphore:withTimeout:")) : 0;
    if (!m || !p_sem_wait || !p_time)
        return;
    method_setImplementation(m, (IMP)ac_wait);
    done = 1;
    put("hook accounts\n");
}

/* Notes asks for a Touch ID sensor through coreauthd, which does not run here: +touchIDHardwareIsAvailable raised an exception
 * 35393 times in a row in Run 242, and Notes stood still.  This phone has no such sensor (nor has the iPhone 4S). */
static BOOL no_touch(id self, SEL cmd) { (void)self; (void)cmd; return 0; }
static void touch_hook(void)
{
    static int done;
    Class c = done ? 0 : objc_getClass("ICPasswordUtilities");
    Method m = c ? class_getInstanceMethod(object_getClass(c), sel_registerName("touchIDHardwareIsAvailable")) : 0;
    if (!m)
        return;
    method_setImplementation(m, (IMP)no_touch);
    done = 1;
    put("hook touch id\n");
}

/* GeoServices refuses a map tile of more than 512000 bytes ("too big to parse"); today's tiles of big cities can be larger.
 * For those the steps of -[GEOVectorTile initWithTileData:localizationData:tileKey:] after its check, in the same order (Run 211
 * looked for initWithVMP4:..., which does not exist, so nothing was changed).  Only sizes and results go to the log, not which tile. */
#define TILE_MAX 0x400000u
#define TILE_INIT "initWithTileData:localizationData:tileKey:"
#define TILE_READ "_initWithVMP4:localizationData:tileKey:"
static unsigned long (*tile_init)(id, SEL, id, id, const void *);
static unsigned big_tiles, tiles_read, tiles_bad, tile_lines;
extern void objc_msgSend(void);
static unsigned long ask(id o, const char *sel) { return ((unsigned long (*)(id, SEL))objc_msgSend)(o, sel_registerName(sel)); }
static void tile_line(const char *what, unsigned a, unsigned b, unsigned c)
{
    char l[80];
    unsigned v[3] = { a, b, c }, n = 0, i;
    int k;
    if (out < 0 || __sync_fetch_and_add(&tile_lines, 1) > 4000)
        return;
    while (what[n] && n < 40) { l[n] = what[n]; n++; }
    for (i = 0; i < 3; i++) {           /* one write for a line: several threads write */
        l[n++] = ' ';
        for (k = 28; k >= 0; k -= 4)
            l[n++] = "0123456789abcdef"[v[i] >> k & 15];
    }
    l[n++] = '\n';
    (void)write(out, l, n);
}
/* us of work so far, all threads together: reading tiles, unpacking pictures, scaling them */
static unsigned work_us[4];                             /* 3: unpacking the photos of 3D cities */
static unsigned now_us(void) { int t[2] = { 0, 0 }; gettimeofday(t, 0); return (unsigned)t[0] * 1000000u + (unsigned)t[1]; }
static void worked(unsigned what, unsigned since) { __sync_fetch_and_add(&work_us[what], now_us() - since); }
static id big_tile(id self, SEL cmd, id data, id names, const void *key)
{
    static const char *const steps[3] = { "_attachRoadPoints", "_findJunctions", "_findOverpasses" };
    unsigned a = (unsigned)ask(data, "length"), n = a + (unsigned)ask(names, "length"), i;
    const char *b = a >= 4 ? (const char *)ask(data, "bytes") : 0;
    id t;
    __sync_fetch_and_add(&tiles_read, 1);
    if (n <= 512000u || n > TILE_MAX || !b || b[0] != 'V' || b[1] != 'M' || b[2] != 'P' || b[3] != '4') {
        i = now_us();
        t = (id)tile_init(self, cmd, data, names, key);
        worked(0, i);
        if (!t || n > 100000u)
            tile_line(t ? "tile read, size" : "tile refused, size", n, 0, 0);
        if (!t)
            __sync_fetch_and_add(&tiles_bad, 1);
        return t;
    }
    __sync_fetch_and_add(&big_tiles, 1);
    t = ((id (*)(id, SEL, id, id, const void *))objc_msgSend)(self, sel_registerName(TILE_READ), data, names, key);
    for (i = 0; t && i < 3; i++)
        if (!((unsigned)ask(t, steps[i]) & 0xffu) && i) {
            tile_line("big tile, failed step, size", i, n, 0);
            ask(t, "release");
            return 0;
        }
    if (t)
        ask(t, "_trimWhitespace");
    tile_line(t ? "big tile read, size" : "big tile refused, size", n, 0, 0);
    return t;
}

/* geod's downloads: how each one ends.  Server's answer and announced size; size and ms at the end; error number and ms. */
static void (*op_answer)(id, SEL, id, id), (*op_failed)(id, SEL, id, id), (*op_done)(id, SEL, id);
static unsigned op_ms(id op) { double t = ((double (*)(id, SEL))objc_msgSend)(op, sel_registerName("elapsed")); return t > 0 && t < 4000000 ? (unsigned)(t * 1000) : 0; }
static void my_answer(id self, SEL cmd, id conn, id resp)
{
    id type = (id)ask(resp, "MIMEType");
    const char *k = type ? (const char *)ask(type, "UTF8String") : 0;
    char kind[40] = "kind ";
    unsigned i;
    for (i = 0; k && k[i] && i < 33; i++)
        kind[5 + i] = k[i];
    tile_line(kind, 0, 0, 0);
    tile_line("download answer, size, ms", (unsigned)ask(resp, "statusCode"), (unsigned)ask(resp, "expectedContentLength"), op_ms(self));
    op_answer(self, cmd, conn, resp);
}
static void my_failed(id self, SEL cmd, id conn, id err)
{
    tile_line("download failed, error, ms", (unsigned)ask(err, "code"), op_ms(self), 0);
    op_failed(self, cmd, conn, err);
}
/* Which layer and zoom level (never which place: x and y stay out), how iOS checks it (1: the last 16 bytes are the MD5 of the rest), whether
 * that is right, and the first bytes.  Offsets from the class in iOS 9.3.5's shared cache (check_names.py checks them). */
#define OP_KEY 36u
#define OP_CHECK 116u
static void my_done(id self, SEL cmd, id conn)
{
    id data = (id)ask(self, "data");
    if (data && *(const unsigned *)((const char *)self + OP_CHECK) == 1) {
        /* Tiles come with a file of names ("VLOC", packed with gzip), and the server puts no MD5 behind those any more: iOS threw them away, and
         * the tile with them (Run 214).  If gzip's own checksum and length are right and it is such a file, the MD5 iOS expects is added.
         * The file stays packed: iOS unpacks it itself (_GEOGunzip).  Everything else goes to iOS's check as it came. */
        static unsigned char *(*sum)(const void *, unsigned, unsigned char *);
        static void (*drop)(void *);
        unsigned len, was = (unsigned)ask(data, "length");
        const unsigned char *packed = (const unsigned char *)ask(data, "bytes");
        unsigned char *o = sp_gunzip(dlsym, (void *)-2, packed, was, TILE_MAX, &len), d[16];
        *(void **)&sum = dlsym((void *)-2, "CC_MD5");
        *(void **)&drop = dlsym((void *)-2, "free");
        if (o && sum && len >= 4 && o[0] == 'V' && o[1] == 'L' && o[2] == 'O' && o[3] == 'C') {
            sum(packed, was, d);
            ((void (*)(id, SEL, const void *, unsigned))objc_msgSend)(data, sel_registerName("appendBytes:length:"), d, 16);
            tile_line("names, packed, unpacked", was, len, 0);
        }
        if (o && drop)
            drop(o);
    }
    const unsigned *key = (const unsigned *)((const char *)self + OP_KEY);
    const unsigned char *b = data ? (const unsigned char *)ask(data, "bytes") : 0;
    unsigned n = data ? (unsigned)ask(data, "length") : 0, good = 2, i, w[2] = { 0, 0 };
    static unsigned char *(*md5)(const void *, unsigned, unsigned char *);
    unsigned char d[16];
    if (!md5)
        *(void **)&md5 = dlsym((void *)-2, "CC_MD5");
    if (b && n >= 16 && md5) {
        md5(b, n - 16, d);
        for (good = 1, i = 0; i < 16; i++)
            if (d[i] != b[n - 16 + i])
                good = 0;
    }
    for (i = 0; b && i < 8 && i < n; i++)
        w[i / 4] |= (unsigned)b[i] << (24 - 8 * (i % 4));
    tile_line("tile layer, zoom, check", key[1] >> 26, key[0] & 63u, *(const unsigned *)((const char *)self + OP_CHECK));
    tile_line("tile size, sum right", n, good, 0);
    tile_line("tile starts", w[0], w[1], 0);
    tile_line("download complete, size, ms", n, op_ms(self), 0);
    op_done(self, cmd, conn);
}

/* Satellite in Maps.  VectorKit uses two chips of the iPhone and does not look whether they are there: the JPEG unit through Celestial
 * (invalid decoder, Run 211) and the scaler through IOSurfaceAccelerator (no run loop source, Run 213).  softpic.h does the work instead.
 * VectorKit finds Celestial's functions by name, and the scaler's through its own pointers; those are changed only if each is what it must be. */
#define VK_DLSYM 0xbb57accu             /* iOS 9.3.5 13G36, iPhone4,1: __la_symbol_ptr, from the start of VectorKit */
#define VK_SCALER 0xbb57380u            /* IOSurfaceAcceleratorCreate, GetRunLoopSource, SetCustomFilter, TransformSurface */
#define FIG_CANCELLED (-16072)
static void *(*real_dlsym)(void *, const char *);
static sp_ref *fig_format;              /* the option's name in Celestial */
static unsigned pics, pics_bad, scaled, scaled_bad, fig_seq;
static int soft;
static sp_ref (*p_retain)(sp_ref), (*p_source)(sp_ref, long, void *);
static void *(*p_block_copy)(const void *);
static void (*p_block_drop)(const void *), (*p_async)(void *, void *, void (*)(void *));
static void *(*p_queue)(long, unsigned long);
struct fig_block { void *isa; int flags, res; void (*call)(struct fig_block *, sp_ref, unsigned long, long, sp_ref); };
#include "figjobs.h"
struct fig_job { struct fj j; sp_ref session, data; struct fig_block *done; unsigned fmt; };

static unsigned fig_fmt(sp_ref options)
{
    unsigned f = 0;
    sp_ref n = options && fig_format ? sp_get(options, *fig_format) : 0;
    if (n)
        sp_numget(n, 3, &f);
    return f;
}
/* 3D cities: photos that vk_data marked; see heicpic.h.  0, or what failed; *out belongs to the caller. */
static unsigned tiles_3d, photos_3d, heics, heics_bad;
static int heic_decode(const unsigned char *f, unsigned n, unsigned fmt, sp_ref *out)
{
    sp_ref pb = 0;
    const unsigned char *pic;
    unsigned char *mem = 0, *bits = 0;
    unsigned len, x, y;
    hp_dec *d;
    int e = 90;
    *out = 0;
    if (fmt != SP_420F)
        return 91;
    if (!(d = sp_malloc(sizeof(*d))))
        return e;
    for (x = 0; x < sizeof(*d); x++)
        ((unsigned char *)d)[x] = 0;
    if ((e = hp_open(d, f + HP_BOX, n - HP_BOX, &pic, &len)))
        goto end;
    e = 90;
    if (!(mem = sp_malloc(hp_need(d))) || !(bits = sp_malloc(len)))
        goto end;
    if ((e = hp_decode(d, pic, len, mem, bits)))
        goto end;
    if ((e = sp_make420((unsigned)d->w, (unsigned)d->h, &pb))) {
        e += 92;
        goto end;
    }
    e = 92;
    if (sp_pblock(pb, 0))
        goto end;
    {
        unsigned char *q = sp_pbase(pb, 0), *c = sp_pbase(pb, 1);
        unsigned long qs = sp_pbpr(pb, 0), cs = sp_pbpr(pb, 1);
        for (y = 0; y < (unsigned)d->h; y++)
            for (x = 0; x < (unsigned)d->w; x++) {
                int v = d->out[0][y * (unsigned)d->st[0] + x];
                q[y * qs + x] = d->full ? (unsigned char)v : sp_clip(((v - 16) * 76309 + 32768) >> 16);
            }
        for (y = 0; y < (unsigned)d->ch; y++)
            for (x = 0; x < (unsigned)d->cw * 2u; x++) {
                int v = d->out[1 + (x & 1u)][y * (unsigned)d->st[1] + (x >> 1)];
                c[y * cs + x] = d->full ? (unsigned char)v : sp_clip((((v - 128) * 74606 + 32768) >> 16) + 128);
            }
    }
    sp_pbunlock(pb, 0);
    *out = pb;
    pb = 0;
    e = 0;
end:
    if (pb) sp_free(pb);
    if (bits) sp_mfree(bits);
    if (mem) sp_mfree(mem);
    sp_mfree(d);
    return e;
}
static int fig_decode(sp_ref data, unsigned fmt, sp_ref *out)
{
    unsigned t = now_us(), len = data ? (unsigned)ask((id)data, "length") : 0;
    const unsigned char *f = len ? (const unsigned char *)ask((id)data, "bytes") : 0;
    int e;
    if (f && hp_ours(f, len)) {
        e = heic_decode(f, len, fmt, out);
        worked(3, t);
        t = now_us() - t;
        if (__sync_add_and_fetch(e ? &heics_bad : &heics, 1) <= 12)
            tile_line(e ? "3D photo failed, step, format" : "3D photo made, us, size", e ? (unsigned)e : t, e ? fmt : len, 0);
        return e ? -1 : 0;
    }
    e = sp_decode(data, fmt, out);
    worked(1, t);
    unsigned n = __sync_add_and_fetch(e ? &pics_bad : &pics, 1);
    if (n <= 5)
        tile_line(e ? "picture failed, step, format" : "picture made, format", e ? (unsigned)e : fmt, e ? fmt : 0, 0);
    return e ? -1 : 0;
}
static int fig_create(sp_ref alloc, sp_ref options, sp_ref *out)
{
    (void)alloc; (void)options;
    *out = sp_dict(0, 0, sp_kcb, sp_vcb);       /* only something that can be kept and let go */
    return *out ? 0 : -1;
}
static int fig_now(sp_ref session, sp_ref data, sp_ref options, sp_ref *out) { (void)session; return fig_decode(data, fig_fmt(options), out); }
static int fig_discard(sp_ref session) { (void)session; return 0; }
static void fig_run(void *a)
{
    struct fig_job *j = a;
    sp_ref pb = 0;
    long e = 0;
    if (!fj_off(&j->j))
        e = fig_decode(j->data, j->fmt, &pb);
    if (fj_give(&j->j))
        j->done->call(j->done, j->session, j->j.seq, e, pb);    /* keeps the picture itself if it wants it */
    else
        j->done->call(j->done, j->session, j->j.seq, FIG_CANCELLED, 0);
    fj_done(&j->j);
    if (pb)
        sp_free(pb);
    p_block_drop(j->done);
    sp_free(j->data);
    sp_free(j->session);
    sp_mfree(j);
}
/* The answer never comes from inside the call: VectorKit holds a lock then. */
static unsigned long fig_async(sp_ref session, sp_ref data, sp_ref options, struct fig_block *done)
{
    struct fig_job *j = sp_malloc(sizeof(*j));
    unsigned seq;
    if (!j)
        return 0;
    while (!(seq = __sync_add_and_fetch(&fig_seq, 1)))
        ;
    j->session = p_retain(session);
    j->data = p_retain(data);
    j->fmt = fig_fmt(options);
    j->done = p_block_copy(done);
    fj_add(&j->j, seq);
    p_async(p_queue(0, 0), j, fig_run);
    return seq;
}
static int fig_cancel(sp_ref session, unsigned long seq)
{
    (void)session;
    fj_cancel((unsigned)seq);
    return 0;
}

static int no_scaler(sp_ref alloc, unsigned long type, sp_ref *out) { (void)type; return fig_create(alloc, 0, out); }
static void no_work(void *info) { (void)info; }
static sp_ref scaler_source(sp_ref acc)         /* a source that never has anything to do */
{
    static struct { long version; void *info, *f[7]; void (*perform)(void *); } c;
    static sp_ref src;
    (void)acc;
    c.perform = no_work;
    if (!src)
        src = p_source(0, 0, &c);
    return src;
}
static int scaler_filter(void) { return 0; }    /* softpic.h takes the average */
struct scaler_job { long long x, y, w, h; unsigned to[4]; };
static int scaler_go(sp_ref acc, sp_ref src, sp_ref dst, sp_ref options, const struct scaler_job *j, void *a, void *b, void *c)
{
    unsigned t = now_us();
    int e = sp_scale(src, dst, j->to);
    worked(2, t);
    unsigned n = __sync_add_and_fetch(e ? &scaled_bad : &scaled, 1);
    (void)acc; (void)options; (void)a; (void)b; (void)c;
    if (n <= 5)
        tile_line(e ? "not scaled, reason, to" : "scaled, to", e ? (unsigned)e : j->to[2], e ? j->to[2] : j->to[3], 0);
    static unsigned pairs[8];           /* each pair of kinds once */
    unsigned f = src ? sp_kind(src) : 0, k = dst ? sp_kind(dst) : 0, pair = f * 31u + k + 1u, i;
    for (i = 0; i < 8 && pairs[i] && pairs[i] != pair; i++) ;
    if (i < 8 && !pairs[i]) {
        pairs[i] = pair;
        tile_line("scaler: result, from, to", (unsigned)e, f, k);
        if (e && src && dst) {
            tile_line("  stated format of both, planes", sp_sfmt(src), sp_sfmt(dst), (unsigned)sp_splanes(src) << 16 | (unsigned)sp_splanes(dst));
            tile_line("  bytes a point, bytes a line", (unsigned)sp_sbpe(src) << 16 | (unsigned)sp_sbpe(dst), (unsigned)sp_sbpr(src, 0), (unsigned)sp_sbpr(dst, 0));
        }
    }
    return e;
}
/* VectorKit asks the scaler's driver for its abilities and works out a filter from them, which scaler_filter then ignores. */
static sp_ref scaler_about(unsigned entry, const char *plane, sp_ref key, sp_ref alloc, unsigned options)
{
    static const struct { const char *name; int v; } t[6] = {
        { "IOSurfaceAcceleratorFilterHorizontalTapsCount", 4 }, { "IOSurfaceAcceleratorFilterVerticalTapsCount", 4 },
        { "IOSurfaceAcceleratorFilterHorizontalPhasesCount", 16 }, { "IOSurfaceAcceleratorFilterVerticalPhasesCount", 16 },
        { "IOSurfaceAcceleratorFilterCoefficientsPrePointBits", 2 }, { "IOSurfaceAcceleratorFilterCoefficientsPostPointBits", 14 } };
    sp_ref d = sp_dict(0, 0, sp_kcb, sp_vcb);
    int i;
    (void)entry; (void)plane; (void)key; (void)alloc; (void)options;
    for (i = 0; d && i < 6; i++) {
        sp_ref k = sp_str(0, t[i].name, 0x600), n = sp_num(0, 3, &t[i].v);
        if (k && n)
            sp_set(d, k, n);
        if (k) sp_free(k);
        if (n) sp_free(n);
    }
    return d;
}
static void *vk_dlsym(void *h, const char *name)
{
    static const struct { const char *name; void *mine; } t[6] = {
        { "FigJPEGDecodeSessionCreate", (void *)fig_create }, { "FigJPEGDecodeSessionDiscardCachedBuffers", (void *)fig_discard },
        { "FigJPEGDecodeSessionCreateCVPixelBufferFromData", (void *)fig_now },
        { "FigJPEGDecodeSessionDecodeDataToCVPixelBufferAsynchronously", (void *)fig_async },
        { "FigJPEGDecodeSessionCancelRequest", (void *)fig_cancel }, { "IORegistryEntrySearchCFProperty", (void *)scaler_about } };
    void *a = real_dlsym(h, name);
    int i;
    for (i = 0; name && i < 6; i++)
        if (same(name, t[i].name))
            return t[i].mine;
    if (name && same(name, "kFigJPEGDecodeSessionImageOptionKey_OutputPixelFormat"))
        fig_format = a;
    return a;
}
/* Where VectorKit takes a tile's bytes from what GeoServices gave it (GeoServicesLoadJob::getData, through its table).  A 3D tile with HEIC
 * photos is replaced by a changed copy of itself, which the job then keeps and lets go instead. */
#define VK_GETDATA 0xbb61d84u           /* the place in the table, and what must be there */
#define VK_GETDATA_IS 0x29aa21u
#define VK_JOB_DATA 0x80u
#define VK_JOB_SIZE 0x84u
static const unsigned char *(*real_data)(void *);
static const unsigned char *vk_data(void *job)
{
    static int lock;
    id volatile *place = (id volatile *)((char *)job + VK_JOB_DATA);
    const unsigned char *b;
    unsigned n, k;
    while (__sync_lock_test_and_set(&lock, 1))
        usleep(100);
    b = real_data(job);
    n = *(unsigned *)((char *)job + VK_JOB_SIZE);
    if (b && n >= 64u && b[0] == 'C' && b[1] == '3' && b[2] == 'M' && b[3] == 3 && (unsigned)ask(*place, "length") == n && hp_tile(b, n, 0)) {
        id old = *place, new = (id)ask(old, "mutableCopy");
        unsigned char *m = new ? (unsigned char *)ask(new, "mutableBytes") : 0;
        if (m && (unsigned)ask(new, "length") == n) {
            k = hp_tile(b, n, m);
            *place = new;
            ask(old, "release");
            b = m;
            tiles_3d++;
            photos_3d += k;
        } else if (new)
            ask(new, "release");
    }
    __sync_lock_release(&lock);
    return b;
}

static void soft_hook(char *vk)
{
    static const struct { const char *name; void *mine; } t[4] = {
        { "IOSurfaceAcceleratorCreate", (void *)no_scaler }, { "IOSurfaceAcceleratorGetRunLoopSource", (void *)scaler_source },
        { "IOSurfaceAcceleratorSetCustomFilter", (void *)scaler_filter }, { "IOSurfaceAcceleratorTransformSurface", (void *)scaler_go } };
    static const struct { void *to; const char *name; } g[] = { { &p_retain, "CFRetain" }, { &p_source, "CFRunLoopSourceCreate" },
        { &p_block_copy, "_Block_copy" }, { &p_block_drop, "_Block_release" }, { &p_async, "dispatch_async_f" }, { &p_queue, "dispatch_get_global_queue" } };
    void **slot = (void **)(vk + VK_DLSYM), **sc = (void **)(vk + VK_SCALER), *d = (void *)-2;
    int i, bad = sp_start(dlsym, d);
    *(void **)&real_dlsym = dlsym(d, "dlsym");
    for (i = 0; i < 6; i++)
        if (!(*(void **)g[i].to = dlsym(d, g[i].name)))
            bad = 100 + i;
    if (!real_dlsym || *slot != (void *)real_dlsym)
        bad = 200;
    for (i = 0; i < 4; i++)
        if (!sc[i] || sc[i] != dlsym(d, t[i].name))
            bad = 201 + i;
    if (!bad) {
        for (i = 0; i < 4; i++)
            sc[i] = t[i].mine;
        *slot = (void *)vk_dlsym;
        soft = 1;
        slot = (void **)(vk + VK_GETDATA);
        if (*slot == (void *)(vk + VK_GETDATA_IS)) {
            *(void **)&real_data = *slot;
            __sync_synchronize();
            *slot = (void *)vk_data;
            put("hook 3D tiles\n");
        } else
            put("no hook for 3D tiles\n");
    }
    put(bad ? "no hook for pictures, reason" : "hook pictures"); hex((unsigned)bad); put("\n");
}

static int swap(const char *cls, const char *sel, IMP mine, void *old)
{
    Class c = objc_getClass(cls);
    Method m = c ? class_getInstanceMethod(c, sel_registerName(sel)) : 0;
    if (!m)
        return 0;
    *(IMP *)old = method_getImplementation(m);
    method_setImplementation(m, mine);
    return 1;
}
/* geod never has more than three files on the way (_GEOSimpleTileRequesterScheduler sendNextRequestIfNecessary: it goes on while its list
 * _inProgress has at most 2), and most of the 0.3 s for each is waiting for the server (Run 215).  A list of our own in that place keeps
 * the same operations but gives a third of their number, so nine run at once.  The scheduler uses only count, addObject: and
 * removeObject:; everything else would go to the real list. */
#define SCHED "_GEOSimpleTileRequesterScheduler"
#define SCHED_BUSY 8u
#define AT_ONCE_BY 3u
static id on_way;
static unsigned most_on_way;
static unsigned few_count(id self, SEL cmd) { (void)self; (void)cmd; return (unsigned)ask(on_way, "count") / AT_ONCE_BY; }
static void few_add(id self, SEL cmd, id o)
{
    unsigned n;
    (void)self;
    ((void (*)(id, SEL, id))objc_msgSend)(on_way, cmd, o);
    n = (unsigned)ask(on_way, "count");
    if (n > most_on_way)
        most_on_way = n;
}
static void few_remove(id self, SEL cmd, id o) { (void)self; ((void (*)(id, SEL, id))objc_msgSend)(on_way, cmd, o); }
static id few_other(id self, SEL cmd, SEL what) { (void)self; (void)cmd; (void)what; return on_way; }
static int more_hook(void)
{
    Class (*new_class)(Class, const char *, unsigned long), c = objc_getClass(SCHED), few;
    void (*new_done)(Class);
    BOOL (*add)(Class, SEL, IMP, const char *);
    id s, mine;
    id volatile *place;
    *(void **)&new_class = dlsym((void *)-2, "objc_allocateClassPair");
    *(void **)&new_done = dlsym((void *)-2, "objc_registerClassPair");
    *(void **)&add = dlsym((void *)-2, "class_addMethod");
    if (!new_class || !new_done || !add || !c || !class_getInstanceMethod(c, sel_registerName("sendNextRequestIfNecessary")) ||
        !(few = new_class(objc_getClass("NSObject"), "J3FewOnWay", 0)))
        return 0;
    (void)add(few, sel_registerName("count"), (IMP)few_count, "I8@0:4");
    (void)add(few, sel_registerName("addObject:"), (IMP)few_add, "v12@0:4@8");
    (void)add(few, sel_registerName("removeObject:"), (IMP)few_remove, "v12@0:4@8");
    (void)add(few, sel_registerName("forwardingTargetForSelector:"), (IMP)few_other, "@12@0:4:8");
    new_done(few);
    s = (id)ask((id)c, "sharedScheduler");
    mine = (id)ask((id)ask((id)few, "alloc"), "init");
    if (!s || !mine)
        return 0;
    place = (id volatile *)((char *)s + SCHED_BUSY);
    on_way = (id)ask((id)ask((id)objc_getClass("NSMutableArray"), "alloc"), "init");
    if (!on_way)
        return 0;
    if (!__sync_bool_compare_and_swap(place, (id)0, mine)) {    /* its own list is there already: that one is used further */
        on_way = *place;
        __sync_synchronize();
        *place = mine;
    }
    return 1;
}
/* Maps tells its push helper (mapspushd, which does not run on this port) that it has started.  iOS then drops the connection on another
 * thread while Maps is still using it, and now and then Maps crashed on the freed object (Run 269, -openConnection).  Without a
 * connection every later message goes to nobody, which is what happens after the drop anyway. */
static void no_push_helper(id self, SEL cmd) { (void)self; (void)cmd; }
static void push_hook(void)
{
    static int done;
    IMP old;
    if (is_maps && !done && swap("MSPMapsPushDaemonRemoteProxy", "_connectToDaemonIfNeeded", (IMP)no_push_helper, &old)) {
        done = 1;
        put("hook push helper\n");
    }
}
static void tile_hook(void)
{
    push_hook();
    static int tile, op, jpeg;
    Class c = objc_getClass("GEOVectorTile");
    if (!tile && c && class_getInstanceMethod(c, sel_registerName(TILE_READ)) && swap("GEOVectorTile", TILE_INIT, (IMP)big_tile, &tile_init)) {
        tile = 1;
        put("hook tiles\n");
    }
    if (is_geo && !op && swap("_GEOTileDownloadOp", "connection:didReceiveResponse:", (IMP)my_answer, &op_answer)) {
        op = 1;
        op += swap("_GEOTileDownloadOp", "connection:didFailWithError:", (IMP)my_failed, &op_failed);
        op += swap("_GEOTileDownloadOp", "connectionDidFinishLoading:", (IMP)my_done, &op_done);
        put("hook downloads"); hex((unsigned)op); hex((unsigned)more_hook()); put("\n");
    }
    if (is_maps && !jpeg) {
        void *d = (void *)-2;
        unsigned (*count)(void), i, k;
        const char *(*name)(unsigned);
        char *(*head)(unsigned);
        *(void **)&count = dlsym(d, "_dyld_image_count");
        *(void **)&name = dlsym(d, "_dyld_get_image_name");
        *(void **)&head = dlsym(d, "_dyld_get_image_header");
        for (i = 0; count && name && head && i < count(); i++) {
            const char *n = name(i), *last = n;
            for (k = 0; n && n[k]; k++)
                if (n[k] == '/')
                    last = n + k + 1;
            if (n && same(last, "VectorKit")) {
                jpeg = 1;
                soft_hook(head(i));
                break;
            }
        }
    }
}

/* Music (Run 262).  iOS keeps a checksum with every song in the library (item_extra.integrity, made with this phone's own number) and forgets where the
 * file is when it is missing: in Run 261 our song could be seen but not played.  iTunes or the store would write it.  The song that j3mediad adds is the
 * user's own file without copy protection, so ask iOS's library code to write the checksum, in Music itself, where it is checked too.
 * In Run 262 none came out, and iOS then deleted its copy of the file.  So log whether iOS knows this phone's number at all (only its length), and for
 * this one song leave the check out (my_path): every other song is still checked, and so is copy protection. */
#define SONG_PID 320300000101LL
#define SONG_FILE_SEL "_cachedLocalPlaybackAssetFilePathWithIntegrityCheck:returningAssetQuality:protectionType:usesPurchaseBundle:"
#define SONG_CHECK "ML3TrackIntegrityVerify(item_extra.integrity, item.item_pid, item.media_type, item_extra.location, item_extra.file_size)"
static unsigned paths[2];                               /* asked for our song; answered with a file */
static id (*real_path)(id, SEL, BOOL, unsigned *, unsigned *, BOOL *);
static id my_path(id self, SEL cmd, BOOL check, unsigned *quality, unsigned *protection, BOOL *bundle)
{
    id item = ((id (*)(id, SEL))objc_msgSend)(self, sel_registerName("mediaItem")), r;
    BOOL ours = item && ((unsigned long long (*)(id, SEL))objc_msgSend)(item, sel_registerName("persistentID")) == SONG_PID;
    r = real_path(self, cmd, ours ? 0 : check, quality, protection, bundle);
    if (ours && paths[0]++ < 20) {
        paths[1] += r != 0;
        put("song: file asked, check, found"); hex(paths[0]); hex((unsigned)check & 0xff); hex(paths[1]); put("\n");
    }
    return r;
}
static void *song_sign(void *arg)
{
    { id (*gestalt)(id), n;             /* the number itself is never written down */
      *(void **)&gestalt = dlsym((void *)-2, "MGCopyAnswer");
      n = ((id (*)(id, SEL, const char *))objc_msgSend)((id)objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), "UniqueDeviceIDData");
      n = gestalt && n ? gestalt(n) : 0;
      put("song: length of the phone's number"); hex(n ? (unsigned)ask(n, "length") : 0); put("\n"); }
    id (*send)(id, SEL) = (id (*)(id, SEL))objc_msgSend, pool, lib, song, raw, text, good;
    unsigned i, had;
    BOOL done = 0;
    for (i = 0; i < 6; i++) {
        usleep(i ? 2000000 : 700000);
        pool = send(send((id)objc_getClass("NSAutoreleasePool"), sel_registerName("alloc")), sel_registerName("init"));
        lib = send((id)objc_getClass("ML3MusicLibrary"), sel_registerName("sharedLibrary"));
        song = lib ? send((id)objc_getClass("ML3Track"), sel_registerName("alloc")) : 0;
        song = song ? ((id (*)(id, SEL, long long, id))objc_msgSend)(song, sel_registerName("initWithPersistentID:inLibrary:"), SONG_PID, lib) : 0;
        if (!song || !((BOOL (*)(id, SEL))objc_msgSend)(song, sel_registerName("existsInLibrary"))) {
            put(song ? "song: not in the library\n" : "song: no library\n");
            continue;                           /* the pool stays: only a few times, and a little */
        }
        raw = send(song, sel_registerName("rawIntegrity"));
        had = raw && ((BOOL (*)(id, SEL, SEL))objc_msgSend)(raw, sel_registerName("respondsToSelector:"), sel_registerName("bytes")) ? (unsigned)ask(raw, "length") : 0;
        if (!had)
            done = ((BOOL (*)(id, SEL))objc_msgSend)(song, sel_registerName("updateIntegrity"));
        raw = send(song, sel_registerName("rawIntegrity"));
        put("song: length now"); hex(raw && ((BOOL (*)(id, SEL, SEL))objc_msgSend)(raw, sel_registerName("respondsToSelector:"), sel_registerName("bytes")) ? (unsigned)ask(raw, "length") : 0); put("\n");
        text = ((id (*)(id, SEL, const char *))objc_msgSend)((id)objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), SONG_CHECK);
        good = ((id (*)(id, SEL, id))objc_msgSend)(song, sel_registerName("valueForProperty:"), text);
        put("song: had, wrote, good"); hex(had); hex((unsigned)done & 0xff);
        hex(good && ((BOOL (*)(id, SEL, SEL))objc_msgSend)(good, sel_registerName("respondsToSelector:"), sel_registerName("boolValue")) ? (unsigned)ask(good, "boolValue") & 0xff : 0xee);
        put("\n");
        send(pool, sel_registerName("drain"));
        if (had || done)
            break;
    }
    return arg;
}

/* Settings hands a new passcode to profiled (Run 281).  Only the answer goes to the log: yes or no, how long it took, and the error's number
 * and kind.  The codes are passed on untouched; neither they nor their lengths are looked at. */
static BOOL (*code_real)(id, SEL, id, id, id *);
static BOOL code_change(id self, SEL cmd, id from, id to, id *err)
{
    extern unsigned long long mach_absolute_time(void);
    id mine = 0, *e = err ? err : &mine;
    unsigned long long t = mach_absolute_time();
    BOOL r;
    put("passcode: change asked\n");
    r = code_real(self, cmd, from, to, e);
    put("passcode: answer, ticks"); hex((unsigned)r & 0xff); hex((unsigned)(mach_absolute_time() - t));
    if (!((unsigned)r & 0xff) && *e) {
        id dom = ((id (*)(id, SEL))objc_msgSend)(*e, sel_registerName("domain"));
        const char *s = dom ? ((const char *(*)(id, SEL))objc_msgSend)(dom, sel_registerName("UTF8String")) : 0;
        put(" error"); hex((unsigned)ask(*e, "code")); put(" "); put(s ? s : "?");
    }
    put("\n");
    return r;
}
static void code_hook(void)
{
    Class c = code_real ? 0 : objc_getClass("MCProfileConnection");
    Method m = c ? class_getInstanceMethod(c, sel_registerName("changePasscodeFrom:to:outError:")) : 0;
    if (!m)
        return;
    code_real = (BOOL (*)(id, SEL, id, id, id *))method_getImplementation(m);
    method_setImplementation(m, (IMP)code_change);
    put("hook passcode\n");
}

static BOOL yes_vib(id self, SEL cmd) { (void)self; (void)cmd; return 1; }
static void hooks(void)
{
    static const struct { const char *cls, *sel; IMP imp; } h[5] = {
        { "MCProfileConnection", "_createAndResumeXPCConnection", (IMP)no_mc },
        { "MCProfileConnection", "_createAndResumePublicXPCConnection", (IMP)no_mc_pub },
        { "IDSDaemonController", "_connectToDaemonWithLaunch:services:commands:capabilities:", (IMP)no_ids },
        { "IDSDaemonController", "blockUntilConnected", (IMP)no_ids_wait },
        { "TLCapabilitiesManager", "hasVibratorCapability", (IMP)yes_vib },     /* Settings > Sounds, Run 244 */
    };
    static unsigned done;
    unsigned i;
    for (i = 0; i < 5; i++) {
        Class c = done >> i & 1 ? 0 : objc_getClass(h[i].cls);
        Method m = c ? class_getInstanceMethod(c, sel_registerName(h[i].sel)) : 0;
        if (m) {
            method_setImplementation(m, h[i].imp);
            done |= 1u << i;
            put("hook"); hex(i); put("\n");
        }
    }
}

#include "wifipass.h"
typedef const void *CF;
static struct passes known;
static int busy, mail = -1, in_wifid;
static unsigned lines, exe_lo, exe_hi;
static CF *k_acc, *k_data, *k_rdata, *k_rattr, *k_yes;
static CF (*cf_get)(CF, CF), (*cf_data)(CF, const u8 *, long);
static BOOL (*cf_text)(CF, char *, long, unsigned);
static long (*cf_len)(CF);
static const u8 *(*cf_ptr)(CF);
static int (*r_add)(CF, CF *), (*r_upd)(CF, CF), (*r_copy)(CF, CF *), (*r_del)(CF), (*r_lock)(CF), (*r_ioctl)(int, unsigned long, void *);
static int (*n_socket)(int, int, int), (*n_bind)(int, const void *, unsigned), (*n_fcntl)(int, int, ...), (*n_chmod)(const char *, unsigned),
    (*n_chown)(const char *, unsigned, unsigned), (*n_unlink)(const char *), (*n_close)(int), *(*n_errno)(void);
static long (*n_send)(int, const void *, unsigned long, int, const void *, unsigned), (*n_recv)(int, void *, unsigned long, int, void *, unsigned *);

static void lock(void) { while (__sync_lock_test_and_set(&busy, 1)) usleep(100); }
static void unlock(void) { __sync_lock_release(&busy); }
static int may(void) { return __sync_fetch_and_add(&lines, 1) < 600; }          /* the log stays small */

/* "keychain", which call, its result, 1 = answered from memory */
static void say(unsigned what, int e, unsigned mem)
{
    if (may()) {
        put("keychain"); hex(what); hex((unsigned)e); hex(mem); put("\n");
    }
}

struct sun { u8 len, family; char path[104]; };
static const char *const box[2] = { "/var/run/j3wifi.sock", "/var/log/j3wifi.sock" };
static unsigned sun_set(struct sun *a, const char *p)
{
    unsigned i;
    for (i = 0; i < sizeof(*a); i++)
        ((volatile u8 *)a)[i] = 0;
    a->family = 1;
    for (i = 0; p[i]; i++)
        a->path[i] = p[i];
    a->len = (u8)(i + 3);
    return i + 3;
}
static void mail_open(void)             /* wifid */
{
    struct sun a;
    unsigned i, n;
    int s = n_socket(1, 2, 0);
    for (i = 0; s >= 0 && i < 2; i++) {
        n = sun_set(&a, box[i]);
        n_unlink(box[i]);
        if (!n_bind(s, &a, n)) {
            int e = n_chown(box[i], 501, 501) | n_chmod(box[i], 0600) | n_fcntl(s, 4, 4);       /* do not wait */
            mail = s;
            put("mailbox"); hex(i); hex((unsigned)e); put("\n");
            return;
        }
    }
    put("no mailbox\n");
}
static void mail_read(void)
{
    u8 m[MAIL_MAX + 1];
    long n;
    unsigned i;
    for (i = 0; mail >= 0 && i < 32 && (n = n_recv(mail, m, sizeof(m), 0, 0, 0)) > 0; i++)
        mail_take(&known, m, (unsigned)n);
    for (i = 0; i < sizeof(m); i++)
        ((volatile u8 *)m)[i] = 0;
}
static void mail_send(const u8 *acc, unsigned n, const u8 *key, unsigned kn)    /* Settings */
{
    struct sun a;
    u8 m[MAIL_MAX];
    unsigned i, l = mail_pack(m, acc, n, key, kn), al;
    int s = l ? n_socket(1, 2, 0) : -1;
    long ok = -1;
    for (i = 0; s >= 0 && i < 2 && ok < 0; i++) {
        al = sun_set(&a, box[i]);
        ok = n_send(s, m, l, 0, &a, al);
    }
    if (s >= 0)
        n_close(s);
    for (i = 0; i < sizeof(m); i++)
        ((volatile u8 *)m)[i] = 0;
    if (may()) {
        put(ok > 0 ? "handed to wifid\n" : "not handed to wifid\n");
    }
}

static unsigned name_of(CF q, char *b)
{
    CF a = q ? cf_get(q, *k_acc) : 0;
    unsigned n = 0;
    if (!a || !cf_text(a, b, ACC_MAX, 0x08000100u))
        return 0;
    while (b[n])
        n++;
    return n;
}
static void keep(CF q, CF d)            /* d = 0: forget */
{
    char b[ACC_MAX];
    unsigned n = name_of(q, b);
    long k = d ? cf_len(d) : 0;
    const u8 *p = d ? cf_ptr(d) : 0;
    if (!n || k < 0 || k > (long)KEY_MAX || (d && !k))
        return;
    lock();
    mail_read();
    pass_put(&known, (const u8 *)b, n, p, (unsigned)k);
    unlock();
    if (!in_wifid)
        mail_send((const u8 *)b, n, p, (unsigned)k);
}
static int my_add(CF q, CF *res)
{
    int e = r_add(q, res);
    CF d = q ? cf_get(q, *k_data) : 0;
    if (d)
        keep(q, d);
    say(1, e, e && d);
    return d ? 0 : e;
}
static int my_upd(CF q, CF v)
{
    int e = r_upd(q, v);
    CF d = v ? cf_get(v, *k_data) : 0;
    if (d)
        keep(q, d);
    say(2, e, e && d);
    return d ? 0 : e;
}
static int my_del(CF q)
{
    int e = r_del(q);
    keep(q, 0);
    say(4, e, 0);
    return e;
}
static int my_copy(CF q, CF *res)
{
    int e = r_copy(q, res);
    unsigned mem = 0, n;
    char b[ACC_MAX];
    if ((e || (res && !*res)) && q && res && cf_get(q, *k_rdata) == *k_yes && cf_get(q, *k_rattr) != *k_yes && (n = name_of(q, b))) {
        struct pass *p;
        lock();
        mail_read();
        p = pass_find(&known, (const u8 *)b, n);
        if (p && (*res = cf_data(0, p->key, p->key_len)))
            mem = 1;
        unlock();
    }
    say(3, e, mem);
    return mem ? 0 : e;
}
/* 1 = locked, and then nothing is read before the first unlocking; this port has no passcode, which is 3 */
static int my_lock(CF o)
{
    static int last = -99;
    int v = r_lock(o);
    if (v != last && may()) {
        put("lock state"); hex((unsigned)v); put("\n");
    }
    last = v;
    return v == 1 ? 3 : v;
}
static int my_ioctl(int fd, unsigned long rq, void *a)
{
    int e = r_ioctl(fd, rq, a), no = e ? *n_errno() : 0;
    const unsigned *w = a;
    if (rq == 0x802069c8ul && (e || w[4] == 20 || w[4] == 22) && may()) {       /* requests that change something */
        put("driver"); hex(w[4]); hex(w[6]); hex((unsigned)e); hex((unsigned)no); put("\n");
    }
    if (e)
        *n_errno() = no;
    return e;
}
static const char *own_text(const char *s)
{
    return (unsigned)(unsigned long)s >= exe_lo && (unsigned)(unsigned long)s < exe_hi ? s : 0;
}
static void my_log(int on, int level, CF fmt, ...)      /* wifid's own errors */
{
    char f[200], o[260];
    __builtin_va_list ap;
    (void)on; (void)level;
    static unsigned said;               /* counted apart, so that they cannot push out the other lines */
    if (!fmt || !cf_text(fmt, f, sizeof(f), 0x08000100u) || __sync_fetch_and_add(&said, 1) > 600)
        return;
    __builtin_va_start(ap, fmt);
    show(o, sizeof(o), f, ap, own_text);
    __builtin_va_end(ap);
    put("says "); put(o);
}

static unsigned addr(void *p) { return (unsigned)(unsigned long)p; }
static void new_image(unsigned head, long slide)
{
    const struct lead w[7] = {
        { "_SecItemAdd", addr((void *)my_add) }, { "_SecItemUpdate", addr((void *)my_upd) }, { "_SecItemCopyMatching", addr((void *)my_copy) },
        { "_SecItemDelete", addr((void *)my_del) }, { "_MKBGetDeviceLockState", r_lock ? addr((void *)my_lock) : 0 },
        { "_ioctl", in_wifid ? addr((void *)my_ioctl) : 0 }, { "_SCLog", in_wifid ? addr((void *)my_log) : 0 } };
    static const char want[] = "/MobileWiFi";
    static unsigned first;
    const unsigned *c = (const unsigned *)(unsigned long)(head + 28);
    unsigned i, ok = 0;
    (void)slide;
    if (in_wifid && (!first || first == head)) {        /* the program itself comes first */
        first = head;
        ok = 1;
    }
    for (i = 0; !ok && i < ((const unsigned *)(unsigned long)head)[4]; i++, c += c[1] / 4)
        if (c[0] == 13) {                               /* a library's own name */
            const char *n = (const char *)c + c[2];
            unsigned l = 0;
            while (n[l])
                l++;
            ok = l >= sizeof(want) && same(n + l - (sizeof(want) - 1), want);
        }
    if (ok) {
        i = lead(head, w, 7);
        put("led to us"); hex(i); put("\n");
    }
}

static void pass_start(void)
{
    void *d = (void *)-2;
    const char *(*name)(unsigned);
    unsigned (*header)(unsigned);
    void (*watch_images)(void (*)(unsigned, long));
    const char *n;
    unsigned i, l = 0, bad = 0;
    const struct { void *to; const char *name; } g[] = {
        { &k_acc, "kSecAttrAccount" }, { &k_data, "kSecValueData" }, { &k_rdata, "kSecReturnData" }, { &k_rattr, "kSecReturnAttributes" },
        { &k_yes, "kCFBooleanTrue" }, { &cf_get, "CFDictionaryGetValue" }, { &cf_data, "CFDataCreate" }, { &cf_text, "CFStringGetCString" },
        { &cf_len, "CFDataGetLength" }, { &cf_ptr, "CFDataGetBytePtr" }, { &r_add, "SecItemAdd" }, { &r_upd, "SecItemUpdate" },
        { &r_copy, "SecItemCopyMatching" }, { &r_del, "SecItemDelete" }, { &r_ioctl, "ioctl" }, { &n_socket, "socket" }, { &n_bind, "bind" },
        { &n_fcntl, "fcntl" }, { &n_chmod, "chmod" }, { &n_chown, "chown" }, { &n_unlink, "unlink" }, { &n_close, "close" }, { &n_errno, "__error" },
        { &n_send, "sendto" }, { &n_recv, "recvfrom" }, { &name, "_dyld_get_image_name" }, { &header, "_dyld_get_image_header" },
        { &watch_images, "_dyld_register_func_for_add_image" } };
    for (i = 0; i < sizeof(g) / sizeof(g[0]); i++)
        if (!(*(void **)g[i].to = dlsym(d, g[i].name))) {
            put("missing "); put(g[i].name); put("\n");
            bad = 1;
        }
    if (bad)
        return;                         /* everything stays as Apple made it */
    *(void **)&r_lock = dlsym(d, "MKBGetDeviceLockState");
    n = name(0);
    while (n && n[l])
        l++;
    in_wifid = l > 6 && same(n + l - 6, "/wifid");
    exe_lo = header(0);
    exe_hi = exe_lo + 0x10e000;         /* wifid's code and texts */
    if (in_wifid)
        mail_open();
    watch_images(new_image);
}

static int (*p_threads)(unsigned, unsigned **, unsigned *), (*p_info)(unsigned, int, int *, unsigned *),
    (*p_state)(unsigned, int, unsigned *, unsigned *), (*p_stop)(unsigned), (*p_go)(unsigned),
    (*p_read)(unsigned, unsigned, unsigned, unsigned, unsigned *), (*p_free)(unsigned, unsigned, unsigned), (*p_port)(unsigned, unsigned);
static unsigned (*p_self)(void);

static void look(unsigned th, unsigned idx, unsigned use)
{
    unsigned st[17], fr[24], cnt = 17, n = 0, fp, i;
    int kr;
    if (p_stop(th))
        return;
    kr = p_state(th, 1, st, &cnt);
    for (fp = kr ? 0 : st[7]; n < 24 && fp && !(fp & 3); ) {
        unsigned rec[2], got = 0;
        if (p_read(mach_task_self_, fp, 8, (unsigned)rec, &got) || got != 8)
            break;
        fr[n++] = rec[1];
        if (rec[0] <= fp)
            break;
        fp = rec[0];
    }
    p_go(th);                           /* write only when it runs again */
    if (kr)
        return;
    put("thread"); hex(idx); put(" use"); hex(use); put(" pc"); hex(st[15]); hex(st[14]); put(" from");
    for (i = 0; i < n; i++)
        hex(fr[i]);
    put("\n");
}

/* Why an app ends by itself.  iOS's own crash reports do not work on this port. */
static void (*p_on_exc)(void (*)(id)), (*(*p_get_exc)(void))(id), (*old_exc)(id);
static int (*p_sigaction)(int, const void *, void *);
extern void objc_msgSend(void);
#define ASK(r, o, s) ((r (*)(id, SEL))objc_msgSend)((o), sel_registerName(s))
static void put_some(const char *s)     /* the reason can be long */
{
    unsigned n = 0;
    while (s && s[n] && n < 400)
        n++;
    if (out >= 0 && n)
        (void)write(out, s, n);
}
static void on_exc(id e)
{
    id a = e ? ASK(id, e, "callStackReturnAddresses") : 0, t;
    unsigned i, n = a ? ASK(unsigned, a, "count") : 0;
    put("exception ");
    if (e) {
        if ((t = ASK(id, e, "name")))
            put_some(ASK(const char *, t, "UTF8String"));
        put(": ");
        if ((t = ASK(id, e, "reason")))
            put_some(ASK(const char *, t, "UTF8String"));
    }
    put("\nexception from");
    for (i = 0; i < n && i < 40; i++)
        hex(ASK(unsigned, ((id (*)(id, SEL, unsigned))objc_msgSend)(a, sel_registerName("objectAtIndex:"), i), "unsignedIntValue"));
    put("\n");
    if (old_exc && old_exc != on_exc)
        old_exc(e);
}
static void on_signal(int sig, void *info, void *uc)
{
    static const struct { void (*f)(int); unsigned mask; int flags; } normal = { 0, 0, 0 };
    const unsigned *m = *(const unsigned *const *)((const char *)uc + 28), *r = m + 3;   /* fault status, address; r0-r15 */
    unsigned fp = r[7], n;
    (void)info;
    put("signal"); hex((unsigned)sig); put(" address"); hex(m[2]); put(" pc"); hex(r[15]); hex(r[14]); put(" from");
    for (n = 0; n < 40 && fp && !(fp & 3) && p_read; n++) {
        unsigned rec[2], got = 0;
        if (p_read(mach_task_self_, fp, 8, (unsigned)(unsigned long)rec, &got) || got != 8)
            break;
        hex(rec[1]);
        if (rec[0] <= fp)
            break;
        fp = rec[0];
    }
    put("\n");
    p_sigaction(sig, &normal, 0);       /* back at the same instruction the app now ends as it would have */
}
static void ends_hook(void)             /* again and again: the app may set its own */
{
    void (*now)(id);
    if (!p_on_exc || !p_get_exc || (now = p_get_exc()) == on_exc)
        return;
    old_exc = now;
    p_on_exc(on_exc);
}
static void ends_start(void)
{
    static const int sigs[] = { 4, 5, 6, 8, 10, 11, 12 };
    static const struct { void (*f)(int, void *, void *); unsigned mask; int flags; } mine = { on_signal, 0, 0x41 };     /* SA_SIGINFO | SA_ONSTACK */
    void *d = (void *)-2;
    unsigned i;
    *(void **)&p_on_exc = dlsym(d, "NSSetUncaughtExceptionHandler");
    *(void **)&p_get_exc = dlsym(d, "NSGetUncaughtExceptionHandler");
    *(void **)&p_sigaction = dlsym(d, "sigaction");
    for (i = 0; p_sigaction && i < sizeof(sigs) / sizeof(sigs[0]); i++)
        p_sigaction(sigs[i], &mine, 0);
    ends_hook();
    put("ends hook"); hex(p_on_exc && p_get_exc); hex(p_sigaction != 0); put("\n");
}

static void counters(void)             /* numbers from our kernel part: wifi.c show_traffic(), emmc.c */
{
    const volatile unsigned *t = (const volatile unsigned *)0xffff4ca0ul, *d = (const volatile unsigned *)0xffff4fb0ul;
    unsigned i;
    put("traffic");
    for (i = 1; t[0] == 0x4a335754u && i < 16; i++)
        hex(t[i]);
    put(" storage");
    for (i = 0; i < 4; i++)
        hex(d[i]);
    put("\n");
}

#include "memostep.h"
#include "memoprox.h"
static void *watch(void *arg)
{
    unsigned t, i, self = p_self();
    (void)arg;
    for (t = 0; t < (is_geo ? 180u : is_memo ? 60u : 30u); t++) {
        unsigned *list = 0, count = 0;
        for (i = 0; is_maps && !t && !soft && i < 60; i++) {    /* before Maps unpacks its first 3D tile */
            usleep(50000);
            tile_hook();
        }
        usleep(is_geo ? 1000000 : is_memo && !t ? 300000 : t && !is_memo ? 10000000 : 3000000);
        hooks();
        if (is_memo && t < 10)
            mp_hook();
        if (is_memo && t < 10)
            memo_hook();
        if (is_app) {
            accounts_hook();
            touch_hook();
            ends_hook();
        }
        if (is_settings) {
            code_hook();
            ends_hook();
        }
        if (is_geo || is_maps) {
            tile_hook();
            put("tiles read, refused, big"); hex(tiles_read); hex(tiles_bad); hex(big_tiles); put("\n");
            put("reading, unpacking, scaling us"); hex(work_us[0]); hex(work_us[1]); hex(work_us[2]); put(" most on the way"); hex(most_on_way); put("\n");
            if (soft) {
                put("3D tiles, photos, made, failed, us, old way, why, cancelled, late"); hex(tiles_3d); hex(photos_3d); hex(heics); hex(heics_bad); hex(work_us[3]); hex(sp_old); hex(sp_why); hex(fj_cancelled); hex(fj_late); put("\n");
                put("pictures made, failed, scaled, not"); hex(pics); hex(pics_bad); hex(scaled); hex(scaled_bad); put("\n");
            }
        }
        put("time"); hex(t); put(" threads");
        if (p_threads(mach_task_self_, &list, &count))
            count = 0;
        hex(count); put(" skipped");
        for (i = 0; i < 4; i++)
            hex(skipped[i]);
        put(" accounts"); hex(waits[0]); hex(waits[1]);
        put("\n");
        if (is_geo || is_app)
            counters();
        for (i = 0; i < count; i++) {
            int info[10];
            unsigned ic = 10;
            if (list[i] != self && !p_info(list[i], 3, info, &ic) && (!i || is_memo || info[6] == 1 || info[4] > 10))
                look(list[i], i, (unsigned)info[4]);
            p_port(mach_task_self_, list[i]);
        }
        if (count)
            p_free(mach_task_self_, (unsigned)list, count * 4);
    }
    return 0;
}

__attribute__((constructor)) static void start(void)
{
    void *d = (void *)-2, *t;           /* RTLD_DEFAULT */
    int (*make)(void **, const void *, void *(*)(void *), void *);
    out = open("/var/log/j3wifid.log", 0x0209, 0644);                   /* write, append, create */
    {
        const char *(*pn)(void), *(*env)(const char *), *n;
        int (*dir)(const char *, unsigned);
        *(void **)&pn = dlsym(d, "getprogname");
        *(void **)&env = dlsym(d, "getenv");
        *(void **)&dir = dlsym(d, "mkdir");
        n = pn ? pn() : 0;
        is_accounts = n && same(n, "accountsd");
        is_geo = n && same(n, "geod");
        is_maps = n && same(n, "Maps");     /* also is_app */
        is_music = n && same(n, "Music");           /* also is_app */
        is_memo = n && same(n, "VoiceMemos");      /* Run 249, also is_app: looks at every thread, because this one waits */
        is_settings = n && same(n, "Preferences");
        is_app = n && !is_accounts && !is_geo && !same(n, "wifid") && !same(n, "Preferences");
        if (is_accounts)
            out = open("/var/mobile/Library/Logs/j3accountsd.log", 0x0209, 0644);
        if (is_geo)                                     /* the folder that it writes the tiles to */
            out = open("/var/mobile/Library/Caches/GeoServices/j3geod.log", 0x0209, 0644);
        if (is_app && env && dir) {                     /* the app's own folder; the sandbox allows nothing else */
            char p[300];
            unsigned k = 0, i;
            n = env("HOME");
            for (i = 0; n && n[i] && k < 260; i++)
                p[k++] = n[i];
            for (i = 0; i < 13; i++)
                p[k++] = "/Library/Logs"[i];
            p[k] = 0;
            dir(p, 0755);
            for (i = 0; i < 11; i++)
                p[k++] = "/j3app.log"[i];
            out = open(p, 0x0209, 0644);
        }
    }
    if (out < 0)                        /* Settings is not root */
        out = open("/var/mobile/Library/Logs/j3settings.log", 0x0209, 0644);
    put("program starts\n");
    hooks();
    if (is_settings)
        code_hook();
    if (is_memo) {
        *(void **)&ms_send = dlsym(d, "objc_msgSend");
        memo_hook();
        mp_hook();
    }
    if (is_geo || is_maps)
        tile_hook();
    if (is_app) {
        *(void **)&p_sem_wait = dlsym(d, "dispatch_semaphore_wait");
        *(void **)&p_time = dlsym(d, "dispatch_time");
        accounts_hook();
        touch_hook();
    } else if (!is_accounts && !is_geo)
        pass_start();
    *(void **)&p_threads = dlsym(d, "task_threads");
    *(void **)&p_info = dlsym(d, "thread_info");
    *(void **)&p_state = dlsym(d, "thread_get_state");
    *(void **)&p_stop = dlsym(d, "thread_suspend");
    *(void **)&p_go = dlsym(d, "thread_resume");
    *(void **)&p_read = dlsym(d, "vm_read_overwrite");
    if (is_app || is_settings)
        ends_start();
    *(void **)&p_free = dlsym(d, "vm_deallocate");
    *(void **)&p_port = dlsym(d, "mach_port_deallocate");
    *(void **)&p_self = dlsym(d, "mach_thread_self");
    *(void **)&make = dlsym(d, "pthread_create");
    if (!p_threads || !p_info || !p_state || !p_stop || !p_go || !p_read || !p_free || !p_port || !p_self || !make)
        return;
    { unsigned (*slide)(unsigned); *(void **)&slide = dlsym(d, "_dyld_get_image_vmaddr_slide");
      put("slide"); hex(slide ? slide(0) : 0); put(" task_threads"); hex((unsigned)(unsigned long)p_threads); put("\n"); }
    if (is_music) {
        put(swap("MPMediaLibraryPlaybackItemMetadata", SONG_FILE_SEL, (IMP)my_path, &real_path) ? "hook song\n" : "no hook for the song\n");
        (void)make(&t, 0, song_sign, 0);
    }
    (void)make(&t, 0, watch, 0);
}
