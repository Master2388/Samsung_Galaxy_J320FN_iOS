/* Memory map (memmap.h) and the graphics pool, built twice: with and without J3_MEM_MAX; the loop of exy_page_skip in C. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../tools/xnushim_j3/memmap.h"
static const uint32_t holes[][2] = { { 0x87800000, 0x87d00000 }, { 0x89600000, 0x8d980000 }, { 0x94000000, 0x94010000 },
#ifdef J3_MEM_MAX
    { DEV_RAM_PA, DEV_RAM_END },
#endif
    { 0, 0 } };
static uint32_t skip(uint32_t p) { for (int i = 0; holes[i][0]; i++) if (p >= holes[i][0] && p < holes[i][1]) p = holes[i][1]; return p; }
int main(void)
{
    uint32_t p = 0x82000000u, n = 0;
    for (;; p += 0x1000u) {                                  /* must meet the end exactly, or the kernel's loop would run on */
        p = skip(p); assert(p <= (uint32_t)IOS_RAM_END);
        if (p == (uint32_t)IOS_RAM_END) break;
        assert(j3_ios_ram(p) && !(p >= 0x89600000u && p < 0x8d980000u) && !(p >= 0x9eb00000u && p < 0xa0000000u)); n++;
    }
    assert(!j3_ios_ram(0x7ffff000u) && j3_ios_ram(0x80000000u) && j3_ios_ram(0x9eaff000u) && !j3_ios_ram(0x9eb74000u) && !j3_ios_ram(0x9fe00000u));
    assert(!j3_ios_ram((uint32_t)IOS_RAM_END) && !j3_ios_ram(0xc0000000u) && !j3_ios_ram(0xffffffffu));
#ifdef J3_MEM_MAX
    assert(j3_ios_ram(0xa0000000u) && j3_ios_ram(0xbffff000u) && n >> 8 > 880);
#else
    assert(!j3_ios_ram(0xa0000000u));
#endif
    fprintf(stderr, "MiB for programs: %u\n", n >> 8);
    puts("memmap ok"); return 0;
}
