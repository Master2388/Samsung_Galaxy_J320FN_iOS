/*
 * The passcode (Run 283).  Works on the 512 bytes of passrec.h; no iOS and no hardware in here, so tests/passcode_test.c checks it on the Mac.
 * Kept of a passcode: 32 bytes of PBKDF2-HMAC-SHA256 with its own salt.  NEVER kept: the passcode, or how long it is.
 * What it is worth: iOS asks for it.  Data on this port is not encrypted, and whoever has the phone in TWRP can remove the record.
 *   16 rounds, 20 number of changes, 24 salt (16), 40 check value (32)
 */
#ifndef PASSCODE_H
#define PASSCODE_H
#include "passrec.h"
#define PC_ROUNDS   20000u
#define PC_WRONG    0xe00002ceu     /* what Apple's key store answers to a wrong passcode; MobileKeyBag makes -3 of it */
#define PC_DENIED   0xe00002e2u
#define PC_BADARG   0xe00002c2u
#define PC_IOERR    0xe00002bcu

struct sha { uint32_t h[8], n; uint8_t b[64]; };
static void pc_wipe(void *p, uint32_t n) { volatile uint8_t *v = (volatile uint8_t *)p; while (n--) *v++ = 0; }
static inline uint32_t sha_r(uint32_t x, uint32_t n) { return x >> n | x << (32u - n); }
static void sha_block(uint32_t *h, const uint8_t *p)
{
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64], s[8], i, a, b;
    for (i = 0; i < 16u; i++)
        w[i] = (uint32_t)p[4u * i] << 24 | (uint32_t)p[4u * i + 1u] << 16 | (uint32_t)p[4u * i + 2u] << 8 | p[4u * i + 3u];
    for (; i < 64u; i++) {
        a = sha_r(w[i - 15u], 7) ^ sha_r(w[i - 15u], 18) ^ w[i - 15u] >> 3;
        b = sha_r(w[i - 2u], 17) ^ sha_r(w[i - 2u], 19) ^ w[i - 2u] >> 10;
        w[i] = w[i - 16u] + a + w[i - 7u] + b;
    }
    for (i = 0; i < 8u; i++) s[i] = h[i];
    for (i = 0; i < 64u; i++) {
        a = s[7] + (sha_r(s[4], 6) ^ sha_r(s[4], 11) ^ sha_r(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
        b = (sha_r(s[0], 2) ^ sha_r(s[0], 13) ^ sha_r(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        s[7] = s[6]; s[6] = s[5]; s[5] = s[4]; s[4] = s[3] + a; s[3] = s[2]; s[2] = s[1]; s[1] = s[0]; s[0] = a + b;
    }
    for (i = 0; i < 8u; i++) h[i] += s[i];
    pc_wipe(w, sizeof(w)); pc_wipe(s, sizeof(s));
}
static void sha_init(struct sha *c)
{
    static const uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    uint32_t i;
    for (i = 0; i < 8u; i++) c->h[i] = h[i];
    c->n = 0;
}
static void sha_add(struct sha *c, const uint8_t *p, uint32_t n)
{
    while (n--) {
        c->b[c->n++ & 63u] = *p++;
        if (!(c->n & 63u)) sha_block(c->h, c->b);
    }
}
static void sha_end(struct sha *c, uint8_t out[32])
{
    static const uint8_t one = 0x80, zero = 0;
    uint32_t bits = c->n * 8u, i;
    uint8_t len[8] = { 0, 0, 0, 0, (uint8_t)(bits >> 24), (uint8_t)(bits >> 16), (uint8_t)(bits >> 8), (uint8_t)bits };
    sha_add(c, &one, 1);
    while ((c->n & 63u) != 56u) sha_add(c, &zero, 1);
    sha_add(c, len, 8);
    for (i = 0; i < 32u; i++) out[i] = (uint8_t)(c->h[i / 4u] >> (24u - 8u * (i & 3u)));
    pc_wipe(c, sizeof(*c));
}
static void pc_xor(struct sha *c, const uint8_t key[64], uint8_t x)
{
    uint8_t b[64];
    uint32_t i;
    for (i = 0; i < 64u; i++) b[i] = key[i] ^ x;
    sha_init(c);
    sha_add(c, b, 64);
    pc_wipe(b, 64);
}
/* PBKDF2-HMAC-SHA256, one block of 32 bytes */
static void pc_derive(const uint8_t *pass, uint32_t len, const uint8_t *salt, uint32_t slen, uint32_t rounds, uint8_t out[32])
{
    static const uint8_t first[4] = { 0, 0, 0, 1 };
    struct sha in, ou, c;
    uint8_t key[64] = { 0 }, u[32];
    uint32_t i, r;
    if (len > 64u) { sha_init(&c); sha_add(&c, pass, len); sha_end(&c, key); }
    else for (i = 0; i < len; i++) key[i] = pass[i];
    pc_xor(&in, key, 0x36); pc_xor(&ou, key, 0x5c);
    for (r = 0; r < rounds; r++) {
        c = in;
        if (r) sha_add(&c, u, 32);
        else { sha_add(&c, salt, slen); sha_add(&c, first, 4); }
        sha_end(&c, u);
        c = ou; sha_add(&c, u, 32); sha_end(&c, u);
        for (i = 0; i < 32u; i++) out[i] = r ? out[i] ^ u[i] : u[i];
    }
    pc_wipe(key, 64); pc_wipe(u, 32); pc_wipe(&in, sizeof(in)); pc_wipe(&ou, sizeof(ou));
}

static void pc_put(uint8_t *p, uint32_t at, uint32_t v) { uint32_t i; for (i = 0; i < 4u; i++) p[at + i] = (uint8_t)(v >> 8u * i); }
/* A real record that can be used?  One with an impossible number of rounds counts as damaged, so it never locks anybody out. */
static uint32_t pc_kind(const uint8_t rec[512])
{
    uint32_t k = passrec_kind(rec), r = passrec_word(rec, 16);
    return k == PR_REAL && (r < 1000u || r > 200000u) ? PR_DAMAGED : k;
}
static int pc_right(const uint8_t rec[512], const uint8_t *pass, uint32_t len)
{
    uint8_t t[32], d = 0;
    uint32_t i;
    pc_derive(pass, len, rec + 24, 16, passrec_word(rec, 16), t);
    for (i = 0; i < 32u; i++) d |= t[i] ^ rec[40u + i];
    pc_wipe(t, 32);
    return !d;
}
static void pc_make(uint8_t rec[512], const uint8_t *pass, uint32_t len, const uint8_t salt[16], uint32_t changes)
{
    uint32_t i;
    for (i = 0; i < 512u; i++) rec[i] = 0;
    pc_put(rec, 0, PASSREC_MAGIC); pc_put(rec, 4, PASSREC_VERSION); pc_put(rec, 8, PR_REAL);
    pc_put(rec, 16, PC_ROUNDS); pc_put(rec, 20, changes);
    for (i = 0; i < 16u; i++) rec[24u + i] = salt[i];
    pc_derive(pass, len, salt, 16, PC_ROUNDS, rec + 40);
    pc_put(rec, 508, passrec_crc(rec, 508));
}

/* MobileKeyBag's packed blocks: how many, then for each its length and its bytes, filled up to 4.  Exactly `want` of them, or 0. */
struct pc_part { const uint8_t *p; uint32_t n; };
static int pc_unpack(const uint8_t *b, uint32_t size, struct pc_part *out, uint32_t want)
{
    uint32_t at = 4, i, n;
    if (!b || size < 4u || passrec_word(b, 0) != want)
        return 0;
    for (i = 0; i < want; i++) {
        if (size - at < 4u) return 0;
        n = passrec_word(b, at);
        at += 4u;
        if (n > size - at) return 0;
        out[i].p = b + at; out[i].n = n;
        n = (n + 3u) & ~3u;
        if (n > size - at) {
            if (i + 1u < want) return 0;
            n = size - at;
        }
        at += n;
    }
    return 1;
}

/* What the phone knows.  `store` writes the 512 bytes to their one place and reads them back; not 0 = it did not work, then nothing changes. */
struct pc_state { uint8_t rec[512]; uint32_t kind, locked, wrong; };
static void pc_start(struct pc_state *s, const uint8_t rec[512])
{
    uint32_t i;
    for (i = 0; i < 512u; i++) s->rec[i] = rec[i];
    s->kind = pc_kind(rec);
    s->locked = s->kind == PR_REAL;     /* after a restart: ask */
    s->wrong = 0;
}
static uint32_t pc_check(struct pc_state *s, const uint8_t *pass, uint32_t len, int unlock)
{
    if (s->kind == PR_REAL && !pc_right(s->rec, pass, len)) {
        s->wrong++;                     /* only counted: the waiting times are SpringBoard's, and nothing is ever erased */
        return PC_WRONG;
    }
    s->wrong = 0;
    if (unlock)
        s->locked = 0;
    return 0;
}
static uint32_t pc_change(struct pc_state *s, struct pc_part old, struct pc_part new, const uint8_t salt[16], int (*store)(const uint8_t *))
{
    uint8_t rec[512];
    uint32_t i, e = pc_check(s, old.p, old.n, 0);
    if (e)
        return e;
    if (new.n)
        pc_make(rec, new.p, new.n, salt, (s->kind == PR_REAL ? passrec_word(s->rec, 20) : 0u) + 1u);
    else
        for (i = 0; i < 512u; i++) rec[i] = 0;
    if (store(rec))
        return PC_IOERR;
    for (i = 0; i < 512u; i++) s->rec[i] = rec[i];
    s->kind = new.n ? PR_REAL : PR_NONE;
    s->locked = 0;
    return 0;
}
#endif
