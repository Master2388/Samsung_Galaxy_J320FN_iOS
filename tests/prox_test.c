/* Host test for tools/xnushim_j3/prox.h: a simulated CM36672P listens on the two lines and checks the I2C rules. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
static int low[2], chip_low, scl = 1, sda = 1, present = 1;    /* lines as seen */
static int state, bits, sh, out, addressed, nbyte, reading, cmd, starts, stops;
static uint16_t regs[16];
static int lastlo;
static void edge(void)
{
    int nscl = !low[1], nsda = !(low[0] || chip_low);
    if (scl && nscl && sda != nsda) {           /* start or stop */
        if (!nsda) { starts++; state = 1; bits = sh = nbyte = 0; chip_low = 0; }
        else { stops++; state = 0; }
    } else if (!scl && nscl && state) {         /* the clock rises: a bit counts */
        if (bits < 8) { if (!reading || !nbyte) sh = sh << 1 | nsda; }
        else if (reading && nbyte && nsda) state = 0;          /* the master has enough */
        bits++;
    } else if (scl && !nscl && state) {         /* the clock falls: the chip may change the line */
        chip_low = 0;
        if (bits == 8) {
            if (!nbyte) { reading = sh & 1; addressed = present && sh >> 1 == 0x60; if (!addressed) state = 0; }
            else if (!reading && nbyte == 1) cmd = sh & 15;
            else if (!reading && nbyte == 2) lastlo = sh;
            else if (!reading && nbyte == 3) regs[cmd] = (uint16_t)(sh << 8 | lastlo);
            if (addressed && (!reading || !nbyte)) chip_low = 1;
        } else {
            if (bits == 9) { bits = sh = 0; nbyte++; }
            if (reading && nbyte && bits < 8) { out = nbyte == 1 ? regs[cmd] & 255 : regs[cmd] >> 8; chip_low = !(out >> (7 - bits) & 1); }
        }
    }
    scl = nscl; sda = !(low[0] || chip_low);
}
static void px_pull(int line, int l) { low[line] = l; edge(); }
static uint32_t px_read(void) { return (uint32_t)sda; }
static void px_wait(void) { }
#include "../tools/xnushim_j3/prox.h"
int main(void)
{
    uint32_t v = 0;
    regs[8] = 0x1234;
    assert(!px_word(8, &v) && v == 0x1234);
    assert(!px_switch(1) && regs[3] == 0x3a8 && regs[4] == 0x4310 && regs[5] == 3 && regs[6] == 12 && regs[7] == 18);
    assert(!px_switch(0) && regs[3] == 1 && regs[4] == 0x4310);
    assert(starts == 2 + 5 + 2 + 1 && stops == 1 + 5 + 1 + 1 && scl && sda);
    present = 0;
    assert(px_switch(1) && px_bad == (1u | 3u << 4 | 1u << 8) && px_word(8, &v) && scl && sda);      /* no chip: an error, and both lines are free again */
    puts("prox OK");
    return 0;
}
