/* Voice Memos, Run 265: while a recording plays through the earpiece, the app asks iOS for the proximity sensor, so that the screen goes dark at the ear.
 * Apple's app does not do that by itself.  Uses only UIDevice's public switch; the rest is iOS's own.  Included by j3wifid.c after memostep.h. */
#define MP_APP "RCRecordingsTableViewController"
static ms_fn mp_begin_was, mp_stop_was;
static unsigned mp_lines;
static int mp_earpiece(void)
{
    unsigned long s = ms_ask((unsigned long)objc_getClass("AVAudioSession"), "sharedInstance");
    unsigned long p = ms_ask(ms_ask(ms_ask(ms_ask(s, "currentRoute"), "outputs"), "firstObject"), "portType");
    unsigned long want = ms_send(objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), "Receiver");
    return p && (ms_send((void *)p, sel_registerName("isEqualToString:"), want) & 0xffu);
}
static void mp_set(int on)
{
    unsigned long d = ms_ask((unsigned long)objc_getClass("UIDevice"), "currentDevice");
    if (!d) return;
    ms_send((void *)d, sel_registerName("setProximityMonitoringEnabled:"), (unsigned long)on);
    if (mp_lines++ < 40) { put("memo at the ear: asked"); hex((unsigned)on); put(" iOS says"); hex((unsigned)(ms_ask(d, "isProximityMonitoringEnabled") & 0xffu)); put("\n"); }
}
static unsigned long mp_begin(void *self, void *cmd, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{
    unsigned long r = mp_begin_was(self, cmd, a, b, c, d);
    mp_set(mp_earpiece());
    return r;
}
static unsigned long mp_stop(void *self, void *cmd, unsigned long a, unsigned long b, unsigned long c, unsigned long d)
{
    unsigned long r = mp_stop_was(self, cmd, a, b, c, d);
    mp_set(0);
    return r;
}
static void mp_hook(void)
{
    Class c = ms_send && !mp_begin_was ? objc_getClass(MP_APP) : 0;
    Method b = c ? class_getInstanceMethod(c, sel_registerName("previewController:playbackDidBeginWithRate:")) : 0;
    Method s = c ? class_getInstanceMethod(c, sel_registerName("previewController:playbackDidStopPlayingWithError:")) : 0;
    if (!b || !s) return;
    mp_stop_was = (ms_fn)method_getImplementation(s);
    mp_begin_was = (ms_fn)method_getImplementation(b);
    method_setImplementation(s, (IMP)mp_stop);
    method_setImplementation(b, (IMP)mp_begin);
    put("memo at the ear: ready\n");
}
