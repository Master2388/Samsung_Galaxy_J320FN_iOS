#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/xnushim_j3/passcode.h"
static uint8_t disk[512]; static int fail, writes;
static int store(const uint8_t *r) { if (fail) return -1; memcpy(disk, r, 512); writes++; return 0; }
static void hex(const uint8_t *p, const char *want) { char t[65]; int i; for (i = 0; i < 32; i++) snprintf(t + 2 * i, 3, "%02x", p[i]); assert(!strcmp(t, want)); }
static uint32_t pack(uint8_t *b, const char *x, const char *y)
{
    uint32_t at = 4, i; const char *v[2] = { x, y };
    memset(b, 0, 512); pc_put(b, 0, y ? 2 : 1);
    for (i = 0; i < (y ? 2u : 1u); i++) { uint32_t n = (uint32_t)strlen(v[i]); pc_put(b, at, n); memcpy(b + at + 4, v[i], n); at += 4 + ((n + 3) & ~3u); }
    return at;
}
static uint32_t change(struct pc_state *s, const char *o, const char *n)
{
    static const uint8_t salt[16] = "some salt bytes"; uint8_t b[512]; struct pc_part p[2];
    assert(pc_unpack(b, pack(b, o, n), p, 2)); return pc_change(s, p[0], p[1], salt, store);
}
#define C(s, t, u) pc_check(s, (const uint8_t *)(t), (uint32_t)strlen(t), u)
int main(int ac, char **av)
{
    uint8_t o[32], b[512]; struct sha c; struct pc_state s; struct pc_part p[2]; uint32_t i, n; char big[200];
    if (ac > 1) {   /* writes a record for "2580" (tests/test_passcode.py) */
        pc_make(disk, (const uint8_t *)"2580", 4, (const uint8_t *)"saltsaltsaltsalt", 7);
        FILE *f = fopen(av[1], "wb"); assert(f && fwrite(disk, 1, 512, f) == 512); fclose(f); return 0;
    }
    sha_init(&c); sha_add(&c, (const uint8_t *)"abc", 3); sha_end(&c, o); hex(o, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    pc_derive((const uint8_t *)"password", 8, (const uint8_t *)"salt", 4, 4096, o); hex(o, "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");
    /* the packed blocks: right, cut off, wrong count, lengths that lie */
    n = pack(b, "1234", "567890"); assert(pc_unpack(b, n, p, 2) && p[0].n == 4 && p[1].n == 6 && !memcmp(p[1].p, "567890", 6));
    assert(!pc_unpack(b, n, p, 1) && !pc_unpack(NULL, n, p, 2));
    for (i = 0; i < 22; i++) assert(!pc_unpack(b, i, p, 2));
    assert(pc_unpack(b, 22, p, 2));
    pc_put(b, 4, 0xfffffffe); assert(!pc_unpack(b, n, p, 2)); pc_put(b, 4, 4); pc_put(b, 12, 0xffffffff); assert(!pc_unpack(b, n, p, 2));
    /* a phone without a passcode */
    pc_start(&s, disk); assert(s.kind == PR_NONE && !s.locked && !C(&s, "", 1));
    fail = 1; assert(change(&s, "", "1234") == PC_IOERR && s.kind == PR_NONE); fail = 0;        /* not stored = not set */
    assert(!change(&s, "", "1234") && s.kind == PR_REAL && !s.locked && writes == 1 && pc_kind(disk) == PR_REAL);
    for (i = 0; i + 4 <= 512; i++) assert(memcmp(disk + i, "1234", 4));
    /* restart: locked; wrong, empty and longer ones do not open it, no number of tries does anything else */
    pc_start(&s, disk); assert(s.locked);
    assert(C(&s, "1235", 1) == PC_WRONG && C(&s, "", 1) == PC_WRONG && C(&s, "12345", 1) == PC_WRONG && s.locked && s.wrong == 3);
    for (i = 0; i < 12; i++) assert(C(&s, "0000", 1) == PC_WRONG);
    assert(writes == 1 && !C(&s, "1234", 0) && s.locked && !s.wrong && !C(&s, "1234", 1) && !s.locked);
    /* change: the old one first */
    assert(change(&s, "9999", "567890") == PC_WRONG && change(&s, "", "") == PC_WRONG && writes == 1);
    fail = 1; assert(change(&s, "1234", "567890") == PC_IOERR && !C(&s, "1234", 1)); fail = 0;
    assert(!change(&s, "1234", "567890") && C(&s, "1234", 1) == PC_WRONG && !C(&s, "567890", 1) && passrec_word(disk, 20) == 2);
    memset(big, 'x', 199); big[199] = 0; assert(!change(&s, "567890", big));     /* longer than a block of the hash */
    pc_start(&s, disk); assert(C(&s, "567890", 1) == PC_WRONG && !C(&s, big, 1));
    assert(!change(&s, big, "")); for (i = 0; i < 512; i++) assert(!disk[i]);     /* off: nothing is left */
    pc_start(&s, disk); assert(s.kind == PR_NONE && !s.locked);
    /* impossible rounds and a damaged record: no passcode, nobody is locked out */
    assert(!change(&s, "", "1")); pc_put(disk, 16, 5); pc_put(disk, 508, passrec_crc(disk, 508)); pc_start(&s, disk); assert(s.kind == PR_DAMAGED && !s.locked);
    assert(!change(&s, "", "2") && s.kind == PR_REAL);
    puts("passcode OK"); return 0;
}
