/* Voice Memos, Run 250: every step of the app on the way to a recording writes that it was called and what came back.
 * Run 249 showed that iOS's sound service is never asked, so the app stops by itself, and it says nothing.
 * Only numbers, error numbers and Apple's own names of steps and errors: no sound, no names of recordings, no file names.
 * Included by j3wifid.c, only used when the program is VoiceMemos. */
typedef unsigned long (*ms_fn)(void *, void *, unsigned long, unsigned long, unsigned long, unsigned long);
/* kind: 0 a number, 1 yes or no, 2 nothing; err: which argument (1 to 4) is an NSError **, 9 = the first argument is an NSError, 8 = name and payload of a message */
static const struct { const char *cls, *sel; unsigned char meta, kind, err; } ms[] = {
    { "RCCaptureSession", "prepareToCaptureWithPreparedHandler:", 0, 2, 0 },
    { "RCCaptureSession", "playCaptureWillStartSoundEffectWithCompletionBlock:", 1, 2, 0 },
    { "RCCaptureSession", "_openAVCaptureSessionAndWaitUntilRunning", 0, 1, 0 },
    { "RCCaptureSession", "_attachInputToCaptureSession:", 0, 1, 0 },
    { "RCCaptureSession", "_closeCaptureSession", 0, 2, 0 },
    { "RCCaptureSession", "_beginAVCapturingToDestinationInitiallyPaused:", 0, 2, 0 },
    { "RCCaptureSession", "_handleCaptureSessionDidError:", 0, 2, 9 },
    { "RCCaptureSession", "_setPostPrepareRequestedState:", 0, 2, 0 },
    { "RCCaptureOutputWriter", "startCaptureSession", 0, 1, 0 },
    { "RCCaptureOutputWriter", "_sessionDidStartRunning:", 0, 2, 0 },
    { "RCCaptureOutputWriter", "_sessionDidStopRunning:", 0, 2, 0 },
    { "RCCaptureOutputWriter", "_sessionErrored:", 0, 2, 0 },
    { "RCCaptureOutputWriter", "_interruptionDidBegin:", 0, 2, 0 },
    { "AVCaptureDevice", "authorizationStatusForMediaType:", 1, 0, 0 },
    { "AVCaptureFigAudioDevice", "isConnected", 0, 1, 0 },
    { "AVCaptureDeviceInput", "_authorizedToUseDevice:", 0, 1, 0 },
    { "AVCaptureDeviceInput", "initWithDevice:error:", 0, 0, 2 },
    { "AVCaptureSession", "_createFigCaptureSession", 0, 0, 0 },
    { "AVCaptureSession", "_canAddInput:failureReason:", 0, 1, 0 },
    { "AVCaptureSession", "addInput:", 0, 2, 0 },
    { "AVCaptureSession", "startRunning", 0, 2, 0 },
    { "AVCaptureSession", "_buildAndRunGraph", 0, 1, 0 },
    { "AVCaptureSession", "_startFigCaptureSession", 0, 1, 0 },
    { "AVCaptureSession", "_setRunning:", 0, 2, 0 },
    { "AVCaptureSession", "_setInterrupted:withReason:", 0, 2, 0 },
    { "AVCaptureSession", "_postRuntimeError:", 0, 2, 9 },
    { "AVCaptureSession", "_handleNotification:payload:", 0, 2, 8 },
    { "AVAudioSession", "setCategory:error:", 0, 1, 2 },
    { "AVAudioSession", "setCategory:withOptions:error:", 0, 1, 3 },
    { "AVAudioSession", "setActive:error:", 0, 1, 2 },
    { "AVAudioSession", "setActive:withOptions:error:", 0, 1, 3 },
    { "RCCaptureInputDevice", "beginRecordingWithCaptureWaveformDataSource:useStartSoundEffect:sessionPreparedBlock:sessionFinishedBlock:", 0, 2, 0 },   /* Run 251: comes after the answer of voicememod */
};
#define MS (sizeof(ms) / sizeof(ms[0]))
static ms_fn ms_was[MS];
static unsigned ms_ok, ms_lines;
static unsigned long (*ms_send)(void *, void *, ...);

static unsigned long ms_ask(unsigned long o, const char *what) { return o ? ms_send((void *)o, sel_registerName(what)) : 0; }
static unsigned long ms_key(unsigned long dict, const char *key)
{
    unsigned long k = dict ? ms_send(objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), key) : 0;
    return k ? ms_send((void *)dict, sel_registerName("objectForKey:"), k) : 0;
}
static void ms_error(unsigned long e)           /* the error and the one below it: number and Apple's name of the area */
{
    unsigned i;
    for (i = 0; e && i < 3; i++) {
        const char *d = (const char *)ms_ask(ms_ask(e, "domain"), "UTF8String");
        put(" error"); hex((unsigned)ms_ask(e, "code")); put(" "); put(d ? d : "?");
        e = ms_key(ms_ask(e, "userInfo"), "NSUnderlyingError");
    }
}
static void ms_head(const char *what, unsigned i)
{
    unsigned t[4] = { 0, 0, 0, 0 };
    gettimeofday(t, 0);
    put(what); hex(t[0]); hex(t[1]); put(" "); put(ms[i].sel);
}
static unsigned long ms_run(unsigned i, void *self, void *cmd, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{
    unsigned long r, *e = 0;
    int say = __sync_fetch_and_add(&ms_lines, 1) < 600;
    if (say) {
        ms_head("step", i);
        if (ms[i].kind == 2 && !ms[i].err) { hex((unsigned)a); hex((unsigned)b); }
        if (ms[i].err == 9) ms_error(a);
        if (ms[i].err == 8) {
            const char *n = (const char *)ms_ask(a, "UTF8String");
            unsigned long v = ms_key(b, "ErrorStatus");
            put(" "); put(n ? n : "?");
            if (v) { put(" status"); hex((unsigned)ms_ask(v, "intValue")); }
        }
        put("\n");
    }
    r = ms_was[i](self, cmd, a, b, c, d);
    if (say) {
        ms_head("done", i);
        if (ms[i].kind != 2) hex(ms[i].kind == 1 ? (unsigned)r & 0xff : (unsigned)r);
        if (ms[i].err == 2) e = (unsigned long *)b;
        if (ms[i].err == 3) e = (unsigned long *)c;
        if (e && !(ms[i].kind == 1 ? r & 0xff : r)) ms_error(*e);
        put("\n");
    }
    return r;
}
#define M(i) static unsigned long ms_##i(void *s, void *m, unsigned long a, unsigned long b, unsigned long c, unsigned long d) { return ms_run(i, s, m, a, b, c, d); }
M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) M(15) M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) M(25) M(26) M(27) M(28) M(29) M(30) M(31)
#undef M
static void memo_hook(void)
{
    static const ms_fn mine[MS] = { ms_0, ms_1, ms_2, ms_3, ms_4, ms_5, ms_6, ms_7, ms_8, ms_9, ms_10, ms_11, ms_12, ms_13, ms_14, ms_15, ms_16,
        ms_17, ms_18, ms_19, ms_20, ms_21, ms_22, ms_23, ms_24, ms_25, ms_26, ms_27, ms_28, ms_29, ms_30, ms_31 };
    unsigned i, was = ms_ok;
    if (!ms_send) return;
    for (i = 0; i < MS; i++) {
        Class c = ms_ok >> i & 1 ? 0 : objc_getClass(ms[i].cls);
        Method m;
        if (c && ms[i].meta) c = object_getClass(c);
        m = c ? class_getInstanceMethod(c, sel_registerName(ms[i].sel)) : 0;
        if (!m) continue;
        ms_was[i] = (ms_fn)method_getImplementation(m);     /* before the change: another thread may call it at once */
        method_setImplementation(m, (IMP)mine[i]);
        ms_ok |= 1u << i;
    }
    if (ms_ok != was) { put("memo steps"); hex(ms_ok); put("\n"); }
}
