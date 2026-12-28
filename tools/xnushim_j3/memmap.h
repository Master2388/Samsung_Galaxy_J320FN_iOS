/* Who uses which part of the phone's 1.5 GiB (0x80000000 to 0xdfffffff).  Physical = virtual inside the kernel.
 *
 *                              J3_MEM=big (until Run 284)      J3_MEM=max
 *   iOS                        0x80000000 to 0x9eb00000        0x80000000 to 0xc0000000: 1 GiB, the most Apple's kernel takes
 *   left out of it (fiq.S)     modem, panic log                the same, and the display's and drivers' part below
 *   display, drivers' buffers  0x9eb00000 to 0xa0000000        the same
 *   graphics pool, 448 MiB     0xa0000000                      0xc0000000
 *   its page tables            0xbc000000                      0xdc000000
 *   free                       0xbc300000 to 0xe0000000        0xdc300000 to 0xe0000000 */
#ifndef J3_MEMMAP_H
#define J3_MEMMAP_H
#define DEV_RAM_PA   0x9eb00000         /* never iOS's */
#define DEV_RAM_END  0xa0000000
#ifdef J3_MEM_MAX
#define IOS_RAM_END  0xc0000000
#else
#define IOS_RAM_END  DEV_RAM_PA
#endif
#ifndef __ASSEMBLER__
/* Is this an address in memory that iOS manages?  (The modem's areas are not looked at: iOS never hands them out.) */
static inline int j3_ios_ram(unsigned pa)
{
    return pa >= 0x80000000u && pa < (unsigned)IOS_RAM_END && (pa < (unsigned)DEV_RAM_PA || pa >= (unsigned)DEV_RAM_END);
}
#endif
#endif
