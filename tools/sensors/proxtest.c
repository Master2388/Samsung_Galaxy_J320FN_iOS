/* Proximity test for TWRP: runs the driver's own bus code (tools/xnushim_j3/prox.h) on the sensor's two GPIO lines through /dev/mem.  Lives in /tmp only.
 * Samsung's driver must have the sensor switched off.  Touches only GPIO 8, 10 (bus) and 141 (the sensor's light) and the sensor's five settings,
 * switches the sensor off at the end and lets go of the lines.  Nothing is saved.
 *   proxtest old    as Run 265: the 0 is written once, while the lines are inputs (after leaving a 1 there, as a bootloader might)
 *   proxtest new    as Run 266: output and then 0, every time; then reads the sensor for 8 seconds
 * arm-none-eabi-gcc -marm -mcpu=cortex-a7 -mfloat-abi=soft -Os -nostdlib -static -ffreestanding -Ttext=0x10000 proxtest.c -lgcc */
#include <stdint.h>
typedef uint32_t u32;
static long sc(long n, long a, long b, long c, long d, long e, long f)
{
    register long r7 __asm__("r7") = n, r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c, r3 __asm__("r3") = d,
        r4 __asm__("r4") = e, r5 __asm__("r5") = f;
    __asm__ volatile("svc 0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory");
    return r0;
}

static volatile u32 *g;
static int old;
static u32 loops = 60;
static void say(const char *s) { u32 n = 0; while (s[n]) n++; sc(4, 1, (long)s, n, 0, 0, 0); }
static void num(u32 v) { char b[12]; int i = 11; b[11] = 0; do b[--i] = (char)('0' + v % 10u); while (v /= 10u); say(" "); say(b + i); }
static void hex(u32 v) { char b[12]; int i; b[0] = ' '; b[1] = '0'; b[2] = 'x'; for (i = 0; i < 8; i++) b[3 + i] = "0123456789abcdef"[v >> (28 - 4 * i) & 15u]; b[11] = 0; say(b); }
static u32 us(void) { u32 t[2]; sc(78, (long)t, 0, 0, 0, 0, 0); return t[0] * 1000000u + t[1]; }
static void nap(u32 ms) { u32 t[2] = { ms / 1000u, ms % 1000u * 1000000u }; sc(162, (long)t, 0, 0, 0, 0, 0); }
#define R(o) g[(o) / 4u]
static void bits(u32 o, u32 m, int set) { R(o) = set ? R(o) | m : R(o) & ~m; __asm__ volatile("dsb"); }
static const u32 line[2] = { 1u << 8, 1u << 10 };
static void px_pull(int l, int low) { bits(8, line[l], low); if (low && !old) bits(0, line[l], 0); }
static u32 px_read(void) { return !!(R(0) & line[0]); }
static void px_wait(void) { u32 i; for (i = 0; i < loops; i++) (void)R(0); }
#include "../xnushim_j3/prox.h"

int main_(long *sp)
{
    const char *a = sp[0] > 1 ? (const char *)sp[2] : "";
    long fd, m;
    u32 i, t, v = 0, best = 0, dir;
    int ok;
    old = a[0] == 'o';
    if (!old && a[0] != 'n') { say("proxtest old|new\n"); return 2; }
    fd = sc(5, (long)"/dev/mem", 0x101002, 0, 0, 0, 0);
    m = fd < 0 ? fd : sc(192, 0, 0x1000, 3, 1, fd, 0x40280);
    if (fd < 0 || (m < 0 && m > -4096)) { say("no /dev/mem\n"); return 1; }
    g = (volatile u32 *)m;
    for (v = 0; v < 3u; v++) { for (i = 0, t = us(); us() - t < 1000u; ) { u32 k; for (k = 0; k < 20u; k++) (void)R(0); i += 20u; } if (i > best) best = i; }
    loops = best / 200u + 1u;
    dir = R(8);
    say("lines"); hex(R(0)); say(" direction"); hex(dir); say(" loops"); num(loops); say("\n");
    if (dir & 0x500u) { say("a line is in use\n"); return 1; }
    if (old) {                                  /* leave a 1 behind, then write the 0 while they are inputs */
        for (i = 0; i < 2u; i++) { bits(8, line[i], 1); bits(0, line[i], 1); bits(8, line[i], 0); }
        for (i = 0; i < 2u; i++) bits(0, line[i], 0);
        bits(8, line[1], 1); px_wait();         /* the clock line alone: does it go low? */
        say("clock line pulled, reads"); num(!!(R(0) & line[1])); say(" (0 = low)\n");
        bits(8, line[1], 0); px_wait();
    }
    bits(0x400, 1u << 13, 1);
    ok = !px_switch(1);
    say(ok ? "sensor answers\n" : "sensor does not answer, where"); if (!ok) { hex(px_bad); say("\n"); }
    for (i = 0; ok && !old && i < 32u; i++) {
        nap(250);
        if (px_word(PX_DATA, &v)) { say("read failed\n"); break; }
        num(v); say(R(0x280) & 1u << 15 ? " far;" : " near;");
        if (i % 8u == 7u) say("\n");
    }
    old = 0;                                    /* always switch it off the working way */
    say(px_switch(0) ? "could not switch it off\n" : "switched off\n");
    bits(0x400, 1u << 13, 0);
    bits(8, line[0] | line[1], 0);
    say("lines"); hex(R(0)); say(" direction"); hex(R(8)); say("\n");
    return 0;
}
__attribute__((naked, noreturn)) void _start(void) { __asm__ volatile("mov r0, sp\n bic sp, sp, #7\n bl main_\n mov r7, #1\n svc 0"); }
