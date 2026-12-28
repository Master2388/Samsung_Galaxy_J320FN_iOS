/* NFC chip, step 1, from TWRP: switch it on, ask who it is, switch it off.  The radio stays off and nothing is stored.
 * Uses Samsung's driver in TWRP's kernel (drivers/nfc/pn547.c).  Lives in /tmp only; run by id_test.sh.  Answers in nci.h. */
#include "nci.h"
#define SET_PWR 0x4004e901u     /* _IOW(0xe9, 1, unsigned int): 1 = on, 0 = off */
static long sc(long n, long a, long b, long c)
{
    register long r7 __asm__("r7") = n, r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    __asm__ volatile("svc 0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2) : "memory");
    return r0;
}
static void ms(int n) { long t[2] = { n / 1000, n % 1000 * 1000000L }; sc(162, (long)t, 0, 0); }
static void say(const char *s) { int n = 0; while (s[n]) n++; sc(4, 1, (long)s, n); }
static void hex(unsigned v, int d) { char c; while (d--) { c = "0123456789abcdef"[v >> (4 * d) & 15u]; sc(4, 1, (long)&c, 1); } }
static nci_u8 in[300];
static int nfc;

/* One message; the file does not wait, so an empty chip answers at once. */
static int ask(const nci_u8 *q, int len)
{
    int i, n = 0;
    long k = sc(4, nfc, (long)q, len);
    if (k != len) { say(" not taken ("); hex((unsigned)k, 8); say(")"); return -1; }
    for (i = 0; i < 500; i++) {
        int want = nci_len(in, n);
        k = sc(3, nfc, (long)in + n, want ? want - n : 3 - n);
        if (k > 0) {
            n += (int)k;
            want = nci_len(in, n);
            if (want && n >= want)
                return n;
        } else
            ms(2);
    }
    return n ? n : -1;
}
static void __attribute__((noreturn)) off(int code) { sc(54, nfc, (long)SET_PWR, 0); say("off\n"); sc(1, code, 0, 0); __builtin_unreachable(); }

void _start(void)
{
    struct nci_reset_rsp r = { 0 };
    struct nci_init_rsp d = { 0 };
    int n, i;
    nfc = (int)sc(5, (long)"/dev/pn547", 2 | 04000, 0);
    if (nfc < 0) { say("NFC: no /dev/pn547 ("); hex((unsigned)nfc, 8); say(")\n"); sc(1, 1, 0, 0); }
    sc(54, nfc, (long)SET_PWR, 0); ms(20);
    if (sc(54, nfc, (long)SET_PWR, 1) < 0) { say("NFC: cannot switch on\n"); off(2); }
    ms(20);
    say("reset:");
    n = ask(nci_reset, sizeof(nci_reset));
    if (n < 0 || !nci_reset_ok(in, n, &r)) { say(" no right answer, bytes "); hex(n < 0 ? 0 : (unsigned)n, 2); say("\n"); off(3); }
    say(" status "); hex(r.status, 2); say(" NCI version "); hex(r.version, 2); say("\ninit:");
    n = ask(nci_init, sizeof(nci_init));
    if (n < 0 || !nci_init_ok(in, n, &d)) { say(" no right answer, bytes "); hex(n < 0 ? 0 : (unsigned)n, 2); say("\n"); off(4); }
    say(" status "); hex(d.status, 2);
    if (!d.status) {
        say(" maker "); hex(d.maker, 2); say(d.maker == 4 ? " (NXP)" : "");
        say(" chip and firmware "); for (i = 0; i < 4; i++) { hex(d.maker_info[i], 2); say(" "); }
        say("interfaces "); hex(d.interfaces, 2);
    }
    say("\n");
    off(d.status ? 5 : 0);
}
