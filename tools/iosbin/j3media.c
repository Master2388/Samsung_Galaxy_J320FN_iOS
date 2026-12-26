/* /usr/lib/libj3media.dylib (Run 232), loaded by mediaserverd: why it ends, and where it waits.  After a crash it ends quietly:
 * in Run 77 iOS's handling of this service's crash stopped the phone.  Its sandbox allows no files
 * of its own, so everything goes to the error output, which j3mediad.c sends to /var/mobile/Library/Logs/j3media.log; iOS's messages go there too. */
extern long write(int, const void *, unsigned long);
extern int usleep(unsigned);
extern void *dlsym(void *, const char *);
extern unsigned mach_task_self_;

static int (*p_sigaction)(int, const void *, void *), (*p_atexit)(void (*)(void));
static void (*p_end)(int);
static int (*p_read)(unsigned, unsigned, unsigned, unsigned, unsigned *), (*p_threads)(unsigned, unsigned **, unsigned *);
static int (*p_state)(unsigned, int, unsigned *, unsigned *), (*p_stop)(unsigned), (*p_go)(unsigned), (*p_port)(unsigned, unsigned);
static int (*p_free)(unsigned, unsigned, unsigned);
static unsigned (*p_self)(void), (*p_images)(void), (*p_head)(unsigned);
static const char *(*p_image)(unsigned);

/* a line is written in one piece: several threads write */
struct line { unsigned n; char s[600]; };
static void add(struct line *l, const char *s) { while (*s && l->n < sizeof(l->s) - 1) l->s[l->n++] = *s++; }
static void hex(struct line *l, unsigned v)
{
    int k;
    if (l->n + 10 > sizeof(l->s)) return;
    l->s[l->n++] = ' ';
    for (k = 28; k >= 0; k -= 4) l->s[l->n++] = "0123456789abcdef"[v >> k & 15];
}
static void end(struct line *l) { l->s[l->n++] = '\n'; (void)write(2, l->s, l->n); }

static void walk(struct line *l, unsigned fp)
{
    unsigned n;
    for (n = 0; n < 40 && fp && !(fp & 3); n++) {
        unsigned rec[2], got = 0;
        if (p_read(mach_task_self_, fp, 8, (unsigned)(unsigned long)rec, &got) || got != 8)
            break;
        hex(l, rec[1]);
        if (rec[0] <= fp)
            break;
        fp = rec[0];
    }
}
static int has(const char *s, const char *w)
{
    for (; *s; s++) {
        unsigned i = 0;
        while (w[i] && s[i] == w[i]) i++;
        if (!w[i]) return 1;
    }
    return 0;
}
static void images(void)                /* the program itself and the plug-ins; everything else is in the shared cache */
{
    static unsigned known;
    unsigned i, n = p_images();
    for (i = known; i < n; i++) {
        const char *s = p_image(i);
        if (s && (!i || has(s, "/Audio/") || has(s, "libSystem.B"))) {
            struct line l = { 0, { 0 } };
            add(&l, "J3 image"); hex(&l, p_head(i)); add(&l, " "); add(&l, s); end(&l);
        }
    }
    known = n;
}
static void on_signal(int sig, void *info, void *uc)
{
    const unsigned *m = *(const unsigned *const *)((const char *)uc + 28), *r = m + 3;   /* fault status, address; r0-r15 */
    struct line l = { 0, { 0 } };
    (void)info;
    add(&l, "J3 signal"); hex(&l, (unsigned)sig); add(&l, " address"); hex(&l, m[2]); add(&l, " pc"); hex(&l, r[15]); hex(&l, r[14]);
    add(&l, " from"); walk(&l, r[7]); end(&l);
    images();
    p_end(128 + sig);
}
static void on_exit(void)
{
    struct line l = { 0, { 0 } };
    add(&l, "J3 exit from"); walk(&l, (unsigned)(unsigned long)__builtin_frame_address(0)); end(&l);
}
/* Run 241: what iOS decides for some short sounds, since Run 244 about vibration, asked as SpringBoard would.  CFShow writes to the error output. */
static void rules(void)
{
    static const unsigned what[] = { 4095, 1005, 1007 };   /* vibrate, alarm, message */
    int (*ask)(unsigned, int, const void **) = (int (*)(unsigned, int, const void **))dlsym((void *)-2, "CMSessionMgrCopySystemSoundAudioBehaviorForSSIDAndPID");
    int (*name)(int, void *, unsigned) = (int (*)(int, void *, unsigned))dlsym((void *)-2, "proc_name");
    void (*show)(const void *) = (void (*)(const void *))dlsym((void *)-2, "CFShow"), (*drop)(const void *) = (void (*)(const void *))dlsym((void *)-2, "CFRelease");
    int pid = 0, i;
    for (i = 2; name && !pid && i < 400; i++) {
        char s[64] = { 0 };
        if (name(i, s, sizeof(s)) > 0 && has(s, "SpringBoard")) pid = i;
    }
    for (i = 0; i < 3; i++) {
        const void *d = 0;
        struct line l = { 0, { 0 } };
        int r = ask ? ask(what[i], pid ? pid : 17, &d) : -1;
        add(&l, "J3 rules"); hex(&l, what[i]); hex(&l, (unsigned)pid); hex(&l, (unsigned)r); hex(&l, d != 0); end(&l);
        if (d && show && drop) { show(d); drop(d); }
    }
}
/* Run 242: at its start this service prepares pictures for the camera's effects (FigPreloadShaders in Celestial), with our graphics driver.  The
 * screen went black, and closing the graphics context ended the service (Run 241).  Sound does not need it: the block that does
 * the work is replaced by one that does nothing, if it is where it was read on the Mac. */
#define LIBSYSTEM  0x20028000u          /* without slide */
#define PRELOAD    0x34a0e29cu          /* the block */
#define PRELOAD_DO 0x25fd439du          /* its code */
static void nothing(void *block) { (void)block; }
static void no_preload(void)
{
    int (*put)(unsigned, unsigned, unsigned, unsigned) = (int (*)(unsigned, unsigned, unsigned, unsigned))dlsym((void *)-2, "vm_write");
    unsigned i, n = p_images(), slide = 1, now = 0, got = 0, mine = (unsigned)(unsigned long)nothing, kr = 1;
    struct line l = { 0, { 0 } };
    for (i = 1; i < n; i++)
        if (p_image(i) && has(p_image(i), "libSystem.B")) slide = p_head(i) - LIBSYSTEM;
    if (put && !(slide & 0xfff) && !p_read(mach_task_self_, PRELOAD + 12 + slide, 4, (unsigned)(unsigned long)&now, &got) && got == 4 && now == PRELOAD_DO + slide)
        kr = (unsigned)put(mach_task_self_, PRELOAD + 12 + slide, (unsigned)(unsigned long)&mine, 4);
    add(&l, kr ? "J3 camera preparation stays" : "J3 camera preparation skipped"); hex(&l, slide); hex(&l, now); hex(&l, kr); end(&l);
}
/* Run 244: vibration.  CoreMedia (FigVibrator, FVIOKit_...) looks for a device named "vibrator" and hands it a dictionary:
 * "hertz_millisecs" = pairs of on (a dictionary with the intensity) or off (false) and milliseconds, "repeat"; a number means stop.
 * This phone has no such device in IOKit, so three of CoreMedia's import pointers lead here, and the pattern goes to our kernel
 * (tools/xnushim_j3/motor.c).  Only if the pointers are the ones that were read on the Mac. */
#define IO_FIND  0
#define IO_NAMED 1
#define IO_SET   2
static const struct { unsigned at, was; } io_slot[3] = { { 0x345b6a1cu, 0x20b50025u }, { 0x345b6a24u, 0x20b508e5u }, { 0x345b6a10u, 0x20b5195du } };
static void *io_was[3];
static const void *vib_dict;
static unsigned vib, vib_conn, vib_lines;
static int vib_kernel(unsigned op, const unsigned *w, unsigned words)
{
    static int (*open)(unsigned, unsigned, unsigned, unsigned *);
    static int (*call)(unsigned, unsigned, const unsigned long long *, unsigned, const void *, unsigned, unsigned long long *, unsigned *, void *, unsigned *);
    unsigned long long in = op, out[4];
    unsigned n = 4;
    if (!vib_conn) {
        *(void **)&open = dlsym((void *)-2, "IOServiceOpen");
        *(void **)&call = dlsym((void *)-2, "IOConnectCallMethod");
        if (!open || !call || open(vib, mach_task_self_, 0, &vib_conn)) { vib_conn = 0; return -1; }
    }
    return call(vib_conn, 53, &in, 1, words ? w : 0, words * 4, out, &n, 0, 0);
}
static void *my_named(const char *name)
{
    void *d = ((void *(*)(const char *))io_was[IO_NAMED])(name);
    const char *v = "vibrator";
    unsigned i = 0;
    while (name && v[i] && name[i] == v[i]) i++;
    if (name && !v[i] && !name[i]) vib_dict = d;
    return d;
}
static unsigned my_find(unsigned port, const void *d)
{
    unsigned (*find)(unsigned, const void *) = (unsigned (*)(unsigned, const void *))io_was[IO_FIND];
    if (d && d == vib_dict) {
        const void *(*matching)(const char *) = (const void *(*)(const char *))dlsym((void *)-2, "IOServiceMatching");
        void (*drop)(const void *) = (void (*)(const void *))dlsym((void *)-2, "CFRelease");
        struct line l = { 0, { 0 } };
        unsigned s;
        vib_dict = 0;
        if (drop) drop(d);              /* the real one would take it, too */
        if (!matching) return 0;
        if (!vib) vib = find(0, matching("SGXDriver543"));      /* kept, so that its number stays */
        s = vib ? find(0, matching("SGXDriver543")) : 0;        /* the caller gives this one back */
        add(&l, "J3 vibrator asked for"); hex(&l, vib); hex(&l, s); end(&l);
        return s;
    }
    return find(port, d);
}
static int my_set(unsigned e, const void *p)
{
    static unsigned long (*type)(const void *), (*t_dict)(void), (*t_num)(void);
    static const void *(*str)(const void *, const char *, unsigned), *(*get)(const void *, const void *), *(*item)(const void *, long), *k_steps, *k_again;
    static long (*count)(const void *);
    static unsigned char (*num)(const void *, long, void *), (*truth)(const void *);
    static int ready;
    unsigned w[65] = { 0 }, n = 0;
    const void *a, *b;
    struct line l = { 0, { 0 } };
    long i, c;
    int r;
    if (!vib || e != vib)
        return ((int (*)(unsigned, const void *))io_was[IO_SET])(e, p);
    if (!ready) {
        void *d = (void *)-2;
        *(void **)&type = dlsym(d, "CFGetTypeID"); *(void **)&t_dict = dlsym(d, "CFDictionaryGetTypeID"); *(void **)&t_num = dlsym(d, "CFNumberGetTypeID");
        *(void **)&str = dlsym(d, "CFStringCreateWithCString"); *(void **)&get = dlsym(d, "CFDictionaryGetValue"); *(void **)&item = dlsym(d, "CFArrayGetValueAtIndex");
        *(void **)&count = dlsym(d, "CFArrayGetCount"); *(void **)&num = dlsym(d, "CFNumberGetValue"); *(void **)&truth = dlsym(d, "CFBooleanGetValue");
        if (!type || !t_dict || !t_num || !str || !get || !item || !count || !num || !truth) return -1;
        k_steps = str(0, "hertz_millisecs", 0x600); k_again = str(0, "repeat", 0x600);
        ready = 1;
    }
    if (p && type(p) == t_dict() && (a = get(p, k_steps))) {
        b = get(p, k_again);
        w[0] = b && truth(b) ? 1 : 0;
        for (i = 0, c = count(a); i + 1 < c && n < 64; i += 2) {
            const void *how = item(a, i), *ms = item(a, i + 1);
            int v = 0;
            if (!ms || type(ms) != t_num() || !num(ms, 3, &v) || v < 0) v = 0;
            w[++n] = (unsigned)(v > 100000 ? 100000 : v) | (how && type(how) == t_dict() ? 0x80000000u : 0);
        }
    }
    r = n ? vib_kernel(3, w, n + 1) : vib_kernel(4, 0, 0);
    if (vib_lines++ < 80) {
        add(&l, n ? "J3 vibrate" : "J3 vibrate stop"); hex(&l, (unsigned)r); hex(&l, n); hex(&l, w[0]);
        for (i = 1; i <= (long)n && i <= 8; i++) hex(&l, w[i]);
        end(&l);
    }
    return 0;
}
static void vibrator(void)
{
    int (*put)(unsigned, unsigned, unsigned, unsigned) = (int (*)(unsigned, unsigned, unsigned, unsigned))dlsym((void *)-2, "vm_write");
    void *mine[3] = { (void *)my_find, (void *)my_named, (void *)my_set };
    unsigned i, n = p_images(), slide = 1, now[3] = { 0 }, got, ok = 0;
    struct line l = { 0, { 0 } };
    for (i = 1; i < n; i++)
        if (p_image(i) && has(p_image(i), "libSystem.B")) slide = p_head(i) - LIBSYSTEM;
    for (i = 0; put && !(slide & 0xfff) && i < 3; i++) {
        got = 0;
        if (!p_read(mach_task_self_, io_slot[i].at + slide, 4, (unsigned)(unsigned long)&now[i], &got) && got == 4 && now[i] == io_slot[i].was + slide) ok++;
        io_was[i] = (void *)(unsigned long)now[i];
    }
    for (i = 0; ok >= 3 && i < 3; i++)          /* the last one first: my_named only starts what the others know */
        if (!put(mach_task_self_, io_slot[2 - i].at + slide, (unsigned)(unsigned long)&mine[2 - i], 4)) ok++;
    add(&l, "J3 vibrator, 6 = there"); hex(&l, ok); hex(&l, now[0]); hex(&l, now[1]); hex(&l, now[2]); end(&l);
}
/* Run 248: programs find the microphone in one list with the cameras (FigCaptureSourceCopySourceInfoDictionaries in Celestial).  iOS makes that list only
 * after it has reached a camera, so here it stayed empty and Voice Memos could not record.  Before that it asks its settings for a list saved earlier:
 * this one question is answered here, with the entry iOS itself makes for the microphone from its AVCaptureSession.plist.  Nothing is saved.
 * When there is a camera driver this has to go. */
#define PREFS      0x34a0b55cu          /* Celestial's pointer to CFPreferencesCopyValue, without slide */
#define PREFS_WAS  0x20846b3du
#define RATE       "<key>PreferredSampleRate</key><integer>44100</integer><key>BitRatePerChannelForPreferredSampleRate</key><integer>64000</integer>"
#define FULL(n)    "<key>AVCaptureSessionPreset" n "</key><dict>" RATE "</dict>"
#define SMALL(n)   "<key>AVCaptureSessionPreset" n "</key><dict>" RATE "<key>RequiredSampleRate</key><integer>22050</integer><key>RequiredBitRatePerChannel</key>" \
                   "<integer>24000</integer><key>RequiredNumChannels</key><integer>1</integer></dict>"
#define MIC_ID     "com.apple.avfoundation.avcapturedevice.built-in_audio:0"
static const char mic_list[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><plist version=\"1.0\"><dict><key>Version</key><integer>37</integer>"
    "<key>Sources</key><array><dict><key>MediaType</key><string>soun</string><key>Attributes</key><dict>"
    "<key>NonLocalizedName</key><string>Microphone</string><key>SourceType</key><integer>2</integer><key>Origin</key><integer>0</integer>"
    "<key>UniqueID</key><string>" MIC_ID "</string><key>ModelID</key><string>" MIC_ID "</string><key>AudioSettingsForPresetsMap</key><dict>"
    FULL("High") FULL("Medium") SMALL("Low") SMALL("352x288") FULL("640x480") FULL("1280x720") FULL("1920x1080") FULL("Photo") FULL("Photo2592x1936")
    FULL("iFrame960x540") FULL("iFrame1280x720") FULL("InputPriority") FULL("VoicemailGreeting")
    "</dict></dict></dict></array></dict></plist>";
static const void *(*prefs_was)(const void *, const void *, const void *, const void *), *mic_info, *mic_key;
static const void *(*cf_keep)(const void *);
static unsigned char (*cf_same)(const void *, const void *);
static const void *my_prefs(const void *key, const void *app, const void *user, const void *host)
{
    static unsigned lines;
    if (key && cf_same(key, mic_key)) {
        struct line l = { 0, { 0 } };
        if (lines++ < 20) { add(&l, "J3 recorder list given"); end(&l); }
        return cf_keep(mic_info);
    }
    return prefs_was(key, app, user, host);
}
static int mic_make(void)
{
    void *d = (void *)-2;
    const void *(*str)(const void *, const char *, unsigned), *(*data)(const void *, const void *, long), *(*list)(const void *, const void *, unsigned long, void *, void *), *raw;
    *(void **)&str = dlsym(d, "CFStringCreateWithCString"); *(void **)&data = dlsym(d, "CFDataCreate"); *(void **)&list = dlsym(d, "CFPropertyListCreateWithData");
    *(void **)&cf_keep = dlsym(d, "CFRetain"); *(void **)&cf_same = dlsym(d, "CFEqual");
    if (!str || !data || !list || !cf_keep || !cf_same || !(raw = data(0, mic_list, sizeof(mic_list) - 1))) return 1;
    mic_info = list(0, raw, 0, 0, 0);
    mic_key = str(0, "CaptureSourceInfo", 0x600);
    return !mic_info || !mic_key;
}
static void recorders(void)
{
    int (*put)(unsigned, unsigned, unsigned, unsigned) = (int (*)(unsigned, unsigned, unsigned, unsigned))dlsym((void *)-2, "vm_write");
    unsigned i, n = p_images(), slide = 1, now = 0, got = 0, mine = (unsigned)(unsigned long)my_prefs, r = 1;
    struct line l = { 0, { 0 } };
    for (i = 1; i < n; i++)
        if (p_image(i) && has(p_image(i), "libSystem.B")) slide = p_head(i) - LIBSYSTEM;
    if (put && !(slide & 0xfff) && !p_read(mach_task_self_, PREFS + slide, 4, (unsigned)(unsigned long)&now, &got) && got == 4 && now == PREFS_WAS + slide && !mic_make()) {
        *(void **)&prefs_was = (void *)(unsigned long)now;
        r = (unsigned)put(mach_task_self_, PREFS + slide, (unsigned)(unsigned long)&mine, 4);
    }
    add(&l, "J3 recorder list, 0 = ready"); hex(&l, r); hex(&l, now); end(&l);
}
/* Run 249: Voice Memos stays at 0 seconds and iOS says nothing.  Each step on the way to the microphone writes what it was given and what came back:
 * numbers only.  Steps of Objective-C classes are wrapped; the start of the sound unit through Celestial's pointer. */
static void *(*o_class)(const char *), *(*o_sel)(const char *), *(*o_method)(void *, void *), *(*o_set)(void *, void *);
static unsigned long (*o_send)(void *, void *);
typedef unsigned long (*step_fn)(void *, void *, unsigned long, unsigned long, unsigned long, unsigned long);
static const struct { const char *cls, *sel; unsigned kind; } step[] = {       /* kind: 0 returns a number (0 = good), 1 yes or no with an NSError ** first, 2 with it third or fourth, 3 nothing */
    { "FigCaptureClientSessionMonitor", "initWithPID:applicationAndLayoutStateHandler:interruptionHandler:", 3 },
    { "FigCaptureClientSessionMonitor", "_handleApplicationStateChange:", 3 },
    { "FigCaptureClientSessionMonitor", "_handleAudioInterruptionChange:", 3 },
    { "BWGraph", "commitConfigurationWithID:error:", 2 },
    { "BWGraph", "start:", 1 },
    { "BWAudioSourceNode", "_setupAudioUnit", 0 },
    { "BWAudioSourceNode", "start:", 1 },
    { "BWAudioSourceNode", "_setCMSessionAudioModeAndSelectMic:", 0 },
    { "BWAudioSourceNode", "_updatePullFormatDescription", 0 },
    { "BWAudioSourceNode", "_setCMSessionPropertyWithKey:value:", 0 },
};
#define STEPS (sizeof(step) / sizeof(step[0]))
static step_fn step_was[STEPS];
static unsigned step_lines;
static volatile unsigned step_look;     /* the next rounds of watch() look at every thread */
static void step_say(const char *what, unsigned i, unsigned a, unsigned b)
{
    struct line l = { 0, { 0 } };
    if (step_lines++ >= 400) return;
    add(&l, what); hex(&l, i); if (i < STEPS) { add(&l, " "); add(&l, step[i].sel); } hex(&l, a); hex(&l, b); end(&l);
}
static unsigned long step_run(unsigned i, void *self, void *cmd, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{
    unsigned long r, code = 0, *err = 0;
    if (!i || i == 4) step_look = 4;
    step_say("J3 step", i, i < 3 ? (unsigned)a : 0, 0);
    r = step_was[i](self, cmd, a, b, c, d);
    if (step[i].kind == 1) err = (unsigned long *)a;
    if (step[i].kind == 2) err = (unsigned long *)c;    /* the 64 bit number is in a and b */
    if (err && !(r & 0xff) && *err) code = o_send((void *)*err, o_sel("code"));
    step_say("J3 done", i, step[i].kind == 3 ? 0 : step[i].kind ? (unsigned)r & 0xff : (unsigned)r, (unsigned)code);
    return r;
}
#define WRAP(i) static unsigned long step_##i(void *s, void *m, unsigned long a, unsigned long b, unsigned long c, unsigned long d) { return step_run(i, s, m, a, b, c, d); }
WRAP(0) WRAP(1) WRAP(2) WRAP(3) WRAP(4) WRAP(5) WRAP(6) WRAP(7) WRAP(8) WRAP(9)
#define UNIT_START     0x34a0b7b4u      /* Celestial's pointer to AudioOutputUnitStart, without slide */
#define UNIT_START_WAS 0x22d85b4du
static int (*unit_was)(void *);
static int my_unit_start(void *u)
{
    int r;
    step_say("J3 sound unit starts", 99, 0, 0);
    r = unit_was(u);
    step_say("J3 sound unit started", 99, (unsigned)r, 0);
    return r;
}
static unsigned steps_ok;
static void step_wrap(void)             /* again from watch(): a class may be there only after the start */
{
    static const step_fn mine[STEPS] = { step_0, step_1, step_2, step_3, step_4, step_5, step_6, step_7, step_8, step_9 };
    void *(*imp)(void *);
    unsigned i;
    *(void **)&o_class = dlsym((void *)-2, "objc_getClass"); *(void **)&o_sel = dlsym((void *)-2, "sel_registerName"); *(void **)&o_method = dlsym((void *)-2, "class_getInstanceMethod");
    *(void **)&o_set = dlsym((void *)-2, "method_setImplementation"); *(void **)&o_send = dlsym((void *)-2, "objc_msgSend");
    *(void **)&imp = dlsym((void *)-2, "method_getImplementation");
    if (o_class && o_sel && o_method && o_set && o_send && imp)
        for (i = 0; i < STEPS; i++) {
            void *c = steps_ok >> i & 1 ? 0 : o_class(step[i].cls), *m = c ? o_method(c, o_sel(step[i].sel)) : 0;
            if (!m) continue;
            *(void **)&step_was[i] = imp(m);    /* before the change: another thread may call it at once */
            o_set(m, (void *)mine[i]);
            steps_ok |= 1u << i;
        }
}
static void steps(void)
{
    int (*put)(unsigned, unsigned, unsigned, unsigned) = (int (*)(unsigned, unsigned, unsigned, unsigned))dlsym((void *)-2, "vm_write");
    unsigned i, n = p_images(), slide = 1, now = 0, got = 0, r = 1, at = (unsigned)(unsigned long)my_unit_start;
    struct line l = { 0, { 0 } };
    step_wrap();
    for (i = 1; i < n; i++)
        if (p_image(i) && has(p_image(i), "libSystem.B")) slide = p_head(i) - LIBSYSTEM;
    if (put && !(slide & 0xfff) && !p_read(mach_task_self_, UNIT_START + slide, 4, (unsigned)(unsigned long)&now, &got) && got == 4 && now == UNIT_START_WAS + slide) {
        *(void **)&unit_was = (void *)(unsigned long)now;
        r = (unsigned)put(mach_task_self_, UNIT_START + slide, (unsigned)(unsigned long)&at, 4);
    }
    add(&l, "J3 steps watched, unit 0 = ready"); hex(&l, steps_ok); hex(&l, r); end(&l);
}
static void *watch(void *arg)
{
    unsigned t, i, look, self = p_self();
    (void)arg;
    for (t = 0; t < 180; t++) {
        unsigned *list = 0, count = 0;
        usleep(t < 10 ? 1000000 : 5000000);
        images();
        if (t < 3 && steps_ok != (1u << STEPS) - 1u) {
            struct line l = { 0, { 0 } };
            step_wrap();
            add(&l, "J3 steps watched later"); hex(&l, steps_ok); end(&l);
        }
        if (t == 14) {
            unsigned char (*there)(void) = (unsigned char (*)(void))dlsym((void *)-2, "FigVibratorIsVibratorAvailable"), (*synth)(void) = (unsigned char (*)(void))dlsym((void *)-2, "CMSessionMgrVibeSynthEngineHasHardwareSupport");
            struct line l = { 0, { 0 } };
            add(&l, "J3 vibrator there, by synthesizer"); hex(&l, there ? there() : 99); hex(&l, synth ? synth() : 99); end(&l);
            rules();
        }
        if (p_threads(mach_task_self_, &list, &count))
            continue;
        look = step_look;
        if (look) step_look = look - 1;
        for (i = 0; i < count; i++) {
            if (list[i] != self && (look || t == 2 || t == 9 || t == 25 || (!i && t % 12 == 0)) && !p_stop(list[i])) {
                unsigned st[17], n = 17;
                struct line l = { 0, { 0 } };
                int kr = p_state(list[i], 1, st, &n);
                add(&l, "J3 time"); hex(&l, t); add(&l, " thread"); hex(&l, i); hex(&l, count);
                if (!kr) { add(&l, " pc"); hex(&l, st[15]); hex(&l, st[14]); add(&l, " from"); walk(&l, st[7]); }
                p_go(list[i]);          /* write only when it runs again */
                end(&l);
            }
            p_port(mach_task_self_, list[i]);
        }
        p_free(mach_task_self_, (unsigned)(unsigned long)list, count * 4);
    }
    return 0;
}

__attribute__((constructor)) static void start(void)
{
    static const int sigs[] = { 4, 5, 6, 8, 10, 11, 12 };
    static const struct { void (*f)(int, void *, void *); unsigned mask; int flags; } mine = { on_signal, 0, 0x41 };    /* SA_SIGINFO | SA_ONSTACK */
    void *d = (void *)-2, *th;
    int (*make)(void **, const void *, void *(*)(void *), void *);
    unsigned i;
    struct line l = { 0, { 0 } };
    const struct { void *to; const char *name; } g[] = {
        { &p_sigaction, "sigaction" }, { &p_atexit, "atexit" }, { &p_end, "_exit" }, { &p_read, "vm_read_overwrite" }, { &p_threads, "task_threads" },
        { &p_state, "thread_get_state" }, { &p_stop, "thread_suspend" }, { &p_go, "thread_resume" }, { &p_port, "mach_port_deallocate" },
        { &p_free, "vm_deallocate" }, { &p_self, "mach_thread_self" }, { &p_images, "_dyld_image_count" },
        { &p_head, "_dyld_get_image_header" }, { &p_image, "_dyld_get_image_name" }, { &make, "pthread_create" } };
    for (i = 0; i < sizeof(g) / sizeof(g[0]); i++)
        if (!(*(void **)g[i].to = dlsym(d, g[i].name))) {
            add(&l, "J3 missing "); add(&l, g[i].name); end(&l);
            return;                     /* everything stays as Apple made it */
        }
    add(&l, "J3 sound service starts"); hex(&l, (unsigned)(unsigned long)p_threads); end(&l);
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
        p_sigaction(sigs[i], &mine, 0);
    p_atexit(on_exit);
    no_preload();
    vibrator();
    recorders();
    steps();
    images();
    (void)make(&th, 0, watch, 0);
}
