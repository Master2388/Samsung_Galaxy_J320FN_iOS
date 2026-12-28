/* Where the kernel keeps the graphics memory (POOL_PA in tools/xnushim_j3/mali.c), and where the chip sees it.
 * The kernel tells us the address of our part; it lies at 0xa0000000 (J3_MEM=big) or 0xc0000000 (J3_MEM=max).
 * Run 287: only the first was known here, every drawing job was refused and the screen stayed black.
 * tests/mali_test.c checks these numbers against the kernel's. */
#ifndef J3_POOL_H
#define J3_POOL_H
#include <stdint.h>
#define J3_POOL_LEN 0x1c000000u
#define J3_POOL_VA  0x04000000u
/* start of the pool that holds pa, or 0 */
static inline uint32_t j3_pool_of(uint32_t pa)
{
    if (pa - 0xa0000000u < J3_POOL_LEN) return 0xa0000000u;
    if (pa - 0xc0000000u < J3_POOL_LEN) return 0xc0000000u;
    return 0;
}
#endif
