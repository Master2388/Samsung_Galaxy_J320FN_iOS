#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/xnushim_j3/passrec.h"
/* With a file name: prints the kind of that record (tests/test_passcode.py compares it with the Python side) */
int main(int n, char **v)
{
    uint8_t r[512] = { 0 }; uint32_t c, i;
    if (n > 1) { FILE *f = fopen(v[1], "rb"); assert(f && fread(r, 1, 512, f) == 512); printf("%u\n", passrec_kind(r)); return 0; }
    assert(passrec_crc((const uint8_t *)"123456789", 9) == 0xcbf43926u && PASSREC_LBA == 200696u);
    assert(passrec_kind(r) == PR_NONE);
    memcpy(r, "J3PC\1\0\0\0\1", 9); assert(passrec_kind(r) == PR_DAMAGED);
    c = passrec_crc(r, 508); for (i = 0; i < 4; i++) r[508 + i] = (uint8_t)(c >> 8 * i);
    assert(passrec_kind(r) == PR_STANDIN);
    for (i = 0; i < 4096; i++) { r[i / 8] ^= 1u << i % 8; assert(passrec_kind(r) == PR_DAMAGED); r[i / 8] ^= 1u << i % 8; }
    memset(r, 0xff, 512); assert(passrec_kind(r) == PR_DAMAGED);
    puts("passrec OK"); return 0;
}
