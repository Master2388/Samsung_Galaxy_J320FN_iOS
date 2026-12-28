/*
 * The passcode record (Run 282): 512 bytes, 8 sectors before the end of the KERNEL partition, far behind the kernel image.
 * tools/j3passcode.py removes it from TWRP; that is the way back in after a forgotten passcode.  No user data depends on it.
 * Anything that is not a whole, correct record counts as "no passcode".
 *   0 "J3PC", 4 version, 8 kind (1 stand-in for tests, 2 a real passcode: not before the way back is proven), 508 CRC-32 of the rest
 */
#ifndef PASSREC_H
#define PASSREC_H
#include <stdint.h>
#define PASSREC_LBA     (159744u + 40960u - 8u)
#define PASSREC_MAGIC   0x4350334au
#define PASSREC_VERSION 1u
enum { PR_NONE = 0, PR_STANDIN = 1, PR_REAL = 2, PR_DAMAGED = 3, PR_UNREAD = 4 };

static inline uint32_t passrec_crc(const uint8_t *p, uint32_t n)
{
    uint32_t c = ~0u, i;
    while (n--) {
        c ^= *p++;
        for (i = 0; i < 8u; i++)
            c = c >> 1 ^ (c & 1u ? 0xedb88320u : 0);
    }
    return ~c;
}
static inline uint32_t passrec_word(const uint8_t *p, uint32_t at) { return p[at] | (uint32_t)p[at + 1] << 8 | (uint32_t)p[at + 2] << 16 | (uint32_t)p[at + 3] << 24; }
static inline uint32_t passrec_kind(const uint8_t *p)
{
    uint32_t i, any = 0, k;
    for (i = 0; i < 512u; i++)
        any |= p[i];
    if (!any)
        return PR_NONE;
    k = passrec_word(p, 8);
    if (passrec_word(p, 0) != PASSREC_MAGIC || passrec_word(p, 4) != PASSREC_VERSION || passrec_word(p, 508) != passrec_crc(p, 508) || (k != PR_STANDIN && k != PR_REAL))
        return PR_DAMAGED;
    return k;
}
#endif
