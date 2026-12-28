/* /usr/libexec/j3install (Run 293): install one app the user supplied (Angry Birds), once.
 *
 * iOS has no App Store sign-in and no USB file channel here, and the app (about 91 MB) is far too big for the
 * read-only system image.  So the app is re-signed ad-hoc (its one code hash is in the kernel trust list) and its
 * .ipa is written raw into the unused CACHE partition from TWRP.  This helper, root, run once by launchd a little
 * after boot, reads the .ipa straight off the eMMC by its fixed offset, lays it in the install staging folder,
 * and asks iOS's own installer (LSApplicationWorkspace, which drives installd) to install it.  installd unpacks
 * the .ipa, allows the ad-hoc signature, repairs the bundle seal and makes the container, exactly as for a
 * side-loaded app.  Nothing of the app is kept in the repository.  A note file means it is not done twice.
 *
 * Only reads the disk, only writes under the staging folder.  Build: tools/iosbin/build_install.sh. */
extern int open(const char *, int, ...);
extern int close(int);
extern long pread(int, void *, unsigned long, long long);
extern long write(int, const void *, unsigned long);
extern int unlink(const char *);
extern int mkdir(const char *, unsigned short);
extern int chown(const char *, unsigned, unsigned);
extern int chmod(const char *, unsigned short);
extern int usleep(unsigned);
extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);

#include "j3install_data.h"   /* IPA_SRC_OFF, IPA_SIZE, IPA_CHK, STAGE_DIR, STAGE_IPA, BUNDLE_ID, WAIT_S */

#define NOTE  "/var/log/j3install.done"
#define DISK  "/dev/rdisk0"
#define DISK2 "/dev/disk0"

typedef void *id;
typedef void *SEL;
typedef void *Class;

static int out = -1;
static void put(const char *s) { unsigned long n = 0; while (s[n]) n++; if (out >= 0) (void)write(out, s, n); }
static void num(long v)
{
    char b[24];
    int i = 23;
    unsigned long u = v < 0 ? 0ul - (unsigned long)v : (unsigned long)v, q, k;
    b[i] = 0;
    do { for (q = 0, k = u; k >= 10; k -= 10) q++; b[--i] = (char)('0' + k); u = q; } while (u);
    if (v < 0) b[--i] = '-';
    put(" "); put(b + i);
}
static void hex(unsigned v)
{
    char b[9]; int i;
    for (i = 7; i >= 0; i--) { unsigned d = v & 0xf; b[i] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v >>= 4; }
    b[8] = 0; put(" 0x"); put(b);
}

static char buf[1 << 16] __attribute__((aligned(4096)));

/* Copy the .ipa out of the raw disk into the staging folder, checking the 32-bit sum compiled in. */
static int stage(void)
{
    int d, f, note;
    unsigned long got = 0;
    unsigned chk = 0;
    if ((note = open(NOTE, 0)) >= 0) { (void)close(note); return 1; }   /* already done */
    (void)mkdir("/var/mobile/Media/PublicStaging", 0755);
    (void)chown("/var/mobile/Media/PublicStaging", 501, 501);
    d = open(DISK, 0);
    if (d < 0) d = open(DISK2, 0);
    if (d < 0) { put("stage: no disk\n"); return -1; }
    f = open(STAGE_IPA, 0x0601 /*O_WRONLY|O_CREAT|O_TRUNC*/, 0644);
    if (f < 0) { (void)close(d); put("stage: no staging file\n"); return -2; }
    while (got < IPA_SIZE) {
        unsigned long want = IPA_SIZE - got;
        long k;
        if (want > sizeof(buf)) want = sizeof(buf);
        k = pread(d, buf, want, IPA_SRC_OFF + (long long)got);
        if (k <= 0) { put("stage: read short at"); num((long)got); put("\n"); (void)close(d); (void)close(f); return -3; }
        if (write(f, buf, (unsigned long)k) != k) { put("stage: write short\n"); (void)close(d); (void)close(f); return -4; }
        { long i; for (i = 0; i < k; i += 4) { unsigned w = (unsigned char)buf[i] | (unsigned)(unsigned char)buf[i+1] << 8 | (unsigned)(unsigned char)buf[i+2] << 16 | (unsigned)(unsigned char)buf[i+3] << 24; chk += w; } }
        got += (unsigned long)k;
    }
    (void)close(d); (void)close(f);
    (void)chown(STAGE_IPA, 501, 501);
    (void)chmod(STAGE_IPA, 0644);
    put("stage: bytes"); num((long)got); put(" sum"); hex(chk); put(IPA_CHK == chk ? " ok\n" : " MISMATCH\n");
    return IPA_CHK == chk ? 0 : -5;
}

static id (*msg)(id, SEL, ...);
static SEL (*sel_)(const char *);
static Class (*cls_)(const char *);
static id cstr(const char *s) { return ((id (*)(id, SEL, const char *))msg)((id)cls_("NSString"), sel_("stringWithUTF8String:"), s); }
static const char *utf8(id o) { return o ? ((const char *(*)(id, SEL))msg)(o, sel_("UTF8String")) : "(nil)"; }

static int install(void)
{
    void *fnd = dlopen("/System/Library/Frameworks/Foundation.framework/Foundation", 1);
    void *lsf = dlopen("/System/Library/Frameworks/MobileCoreServices.framework/MobileCoreServices", 1);
    id ws, path, url, opts, err = 0;
    unsigned char ok;
    if (!fnd || !lsf) { put("install: no frameworks\n"); return -1; }
    *(void **)&msg  = dlsym((void *)-2, "objc_msgSend");
    *(void **)&sel_ = dlsym((void *)-2, "sel_registerName");
    *(void **)&cls_ = dlsym((void *)-2, "objc_getClass");
    if (!msg || !sel_ || !cls_ || !cls_("LSApplicationWorkspace")) { put("install: no objc\n"); return -2; }
    ws = ((id (*)(id, SEL))msg)((id)cls_("LSApplicationWorkspace"), sel_("defaultWorkspace"));
    if (!ws) { put("install: no workspace\n"); return -3; }
    path = cstr(STAGE_IPA);
    url = ((id (*)(id, SEL, id))msg)((id)cls_("NSURL"), sel_("fileURLWithPath:"), path);
    opts = ((id (*)(id, SEL))msg)((id)cls_("NSMutableDictionary"), sel_("dictionary"));
    ((void (*)(id, SEL, id, id))msg)(opts, sel_("setObject:forKey:"), cstr(BUNDLE_ID), cstr("CFBundleIdentifier"));
    put("install: calling installApplication:withOptions:error:\n");
    ok = ((unsigned char (*)(id, SEL, id, id, id *))msg)(ws, sel_("installApplication:withOptions:error:"), url, opts, &err);
    put("install: ok"); num(ok);
    if (!ok && err) {
        id dom = ((id (*)(id, SEL))msg)(err, sel_("domain"));
        long code = ((long (*)(id, SEL))msg)(err, sel_("code"));
        id desc = ((id (*)(id, SEL))msg)(err, sel_("description"));
        put(" domain "); put(utf8(dom)); put(" code"); num(code); put("\n  "); put(utf8(desc));
    }
    put("\n");
    return ok ? 0 : -4;
}

int main(void)
{
    int note, r;
    out = open("/var/log/j3install.log", 0x0209 /*O_WRONLY|O_APPEND|O_CREAT*/, 0644);
    put("helper starts\n");
    usleep(WAIT_S * 1000000u);
    r = stage();
    put("stage result"); num(r); put("\n");
    if (r == 1) { put("already installed\n"); return 0; }
    if (r == 0) {
        r = install();
        (void)unlink(STAGE_IPA);              /* installd has copied it into the bundle */
    }
    if (r == 0 && (note = open(NOTE, 0x0601, 0644)) >= 0) { (void)close(note); put("done\n"); }
    else put("not done; will try again next boot\n");
    return 0;
}
