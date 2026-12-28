/*
 * AppleKeyStore userspace-facing software backend for the SM-J320FN port.
 * Ported from m0xnu (GPL-3.0): reports no passcode/unlocked state, provides
 * an empty configuration plist, and emulates key wrap/unwrap + Speck-CBC
 * software AES until a hardware key engine is implemented.  This unblocks
 * securityd/keybagd/containermanagerd/backboardd during early iOS 9 boot.
 */
#include <stdint.h>

#include "passcode.h"
static struct pc_state code;    /* the passcode; nothing set until emmc.c has read the record */
uint32_t j3_pc_start(const uint8_t *rec)
{
    pc_start(&code, rec);
    return code.kind;
}

/* AppleKeyStore get_device_state (sel 17, 0x80f9fef0): no passcode, unlocked. */
int exy_aks_get_device_state(void *aks, void *uc, uint32_t handle, uint32_t flags,
                             uint8_t *out42)
{
    (void)aks; (void)uc; (void)handle; (void)flags;
    if (out42) {
        for (unsigned i = 0; i < 42u; i++)
            out42[i] = 0u;
        /* 3 no passcode, 1 locked, 0 unlocked.  "Unlocked since boot" is always said (4): nothing is encrypted here, so nothing has to wait
         * for the first unlocking.  Failed tries and "erase" stay 0: no program may ever conclude from us that the phone is to be erased. */
        out42[4] = code.kind != PR_REAL ? 3u : code.locked ? 1u : 0u;
        out42[20] = code.kind == PR_REAL && code.locked ? 5u : 4u;
    }
    return 0;
}

/* AppleKeyStore user-client selectors 26/27 (Device Lock / Device UnLock,
 * handler 0x80fa1d90).  iOS 9.3.5 keybagd/securityd retries Device Lock when
 * the keystore has no registered keybag state object (handler returns
 * kIOReturnNotReady 0xe00002f0 and logs "operation failed" forever).  Our
 * software backend is permanently passcode-free/unlocked, so accept the
 * state transition and report success. */
int exy_aks_device_lock(void *aks, uint32_t selector, void *args)
{
    (void)aks; (void)selector; (void)args;
    return 0;
}

/* AppleKeyStore sel 31 get_configuration (0x80faf5a4): empty XML plist. */
#define aks_iomalloc ((void *(*)(uint32_t))0x80fb6775) /* IOMalloc inside AppleKeyStore, Thumb */
int exy_aks_get_config(void *aks, uint32_t handle, void **out_buf, uint32_t *out_len)
{
    static const char kEmptyPlist[] = "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict/></plist>";
    (void)aks; (void)handle;
    if (!out_buf || !out_len)
        return 0;
    uint32_t n = (uint32_t)(sizeof(kEmptyPlist) - 1u);
    char *p = (char *)aks_iomalloc(n);
    if (!p)
        return -1;
    for (uint32_t i = 0; i < n; i++)
        p[i] = kEmptyPlist[i];
    *out_buf = p;
    *out_len = n;
    return 0;
}

/* AppleKeyStore software AES backend: 128-bit Speck-CBC. */
static inline uint64_t aks_ror64(uint64_t v, unsigned s) { return (v >> s) | (v << (64u - s)); }
static inline uint64_t aks_rol64(uint64_t v, unsigned s) { return (v << s) | (v >> (64u - s)); }

static uint64_t aks_ld64(const uint8_t *p)
{
    uint64_t v = 0ull;
    for (unsigned i = 0; i < 8u; i++) v |= ((uint64_t)p[i]) << (i * 8u);
    return v;
}

static void aks_st64(uint8_t *p, uint64_t v)
{
    for (unsigned i = 0; i < 8u; i++) p[i] = (uint8_t)(v >> (i * 8u));
}

int exy_aks_find_aes(uint8_t *aks)
{
    if (!aks) return 0;
    *(uint32_t *)(aks + 0x88u) = 1u;  /* non-NULL sentinel */
    *(uint32_t *)(aks + 0x8cu) = 64u; /* alignment */
    *(uint32_t *)(aks + 0x90u) = 63u; /* alignment mask */
    *(uint32_t *)(aks + 0x94u) = 64u; /* block size */
    aks[0x98u] = 1u;                  /* UID+custom key supported */
    return 1;
}

int exy_aks_hw_aes(void *aks, int enc, uint8_t *iv, uint8_t *cipher,
                   uint8_t *plain, uint32_t len, uint32_t key_sel,
                   const uint8_t *ukey, uint32_t ukey_len)
{
    (void)aks;
    if (!cipher || !plain || (len & 15u) != 0u || key_sel < 1u || key_sel > 7u)
        return 0;
    uint8_t kb[16];
    for (unsigned i = 0; i < 16u; i++)
        kb[i] = (uint8_t)(0x5au ^ (key_sel * 29u + i * 17u));
    if (key_sel == 3u && ukey && ukey_len) {
        uint32_t n = (ukey_len > 32u) ? 32u : ukey_len;
        for (uint32_t i = 0; i < n; i++)
            kb[i & 15u] ^= ukey[i];
    }
    uint64_t rk[32];
    uint64_t b = aks_ld64(kb), a = aks_ld64(kb + 8);
    for (unsigned i = 0; i < 32u; i++) {
        rk[i] = b;
        a = (aks_ror64(a, 8u) + b) ^ (uint64_t)i;
        b = aks_rol64(b, 3u) ^ a;
    }
    uint64_t iv0 = iv ? aks_ld64(iv) : 0ull;
    uint64_t iv1 = iv ? aks_ld64(iv + 8) : 0ull;
    for (uint32_t off = 0; off < len; off += 16u) {
        if (enc) {
            uint64_t y = aks_ld64(plain + off) ^ iv0;
            uint64_t x = aks_ld64(plain + off + 8u) ^ iv1;
            for (unsigned i = 0; i < 32u; i++) {
                x = (aks_ror64(x, 8u) + y) ^ rk[i];
                y = aks_rol64(y, 3u) ^ x;
            }
            aks_st64(cipher + off, y);
            aks_st64(cipher + off + 8u, x);
            iv0 = y; iv1 = x;
        } else {
            uint64_t c0 = aks_ld64(cipher + off);
            uint64_t c1 = aks_ld64(cipher + off + 8u);
            uint64_t y = c0, x = c1;
            for (int i = 31; i >= 0; i--) {
                y = aks_ror64(y ^ x, 3u);
                x = aks_rol64((x ^ rk[i]) - y, 8u);
            }
            aks_st64(plain + off, y ^ iv0);
            aks_st64(plain + off + 8u, x ^ iv1);
            iv0 = c0; iv1 = c1;
        }
    }
    if (iv) {
        aks_st64(iv, iv0);
        aks_st64(iv + 8, iv1);
    }
    return 1;
}

int exy_aks_wrap_key(void *aks, void *uc, int32_t bag, uint32_t keyclass,
                     uint32_t a4, uint32_t a5,
                     const uint8_t *in_key, uint32_t in_len,
                     uint8_t *out_buf, uint32_t *out_len, uint32_t *out_class)
{
    (void)aks; (void)uc; (void)bag; (void)a4; (void)a5;
    if (!in_key || !in_len || in_len > 64u || !out_len)
        return (int)0xe00002c2u;
    if (!out_buf) {
        *out_len = in_len + 8u;
        if (out_class) *out_class = keyclass;
        return 0;
    }
    if (*out_len < in_len + 8u)
        return (int)0xe00002c2u;
    out_buf[0] = 'A'; out_buf[1] = 'K'; out_buf[2] = 'S'; out_buf[3] = 'W';
    out_buf[4] = (uint8_t)(keyclass & 0xffu);
    out_buf[5] = (uint8_t)((keyclass >> 8) & 0xffu);
    out_buf[6] = (uint8_t)((keyclass >> 16) & 0xffu);
    out_buf[7] = (uint8_t)((keyclass >> 24) & 0xffu);
    for (uint32_t i = 0; i < in_len; i++)
        out_buf[8u + i] = (uint8_t)(in_key[i] ^ (uint8_t)(0x5au ^ (keyclass * 17u + i * 31u)));
    *out_len = in_len + 8u;
    if (out_class) *out_class = keyclass;
    return 0;
}

int exy_aks_unwrap_key(void *aks, void *uc, int32_t bag, uint32_t keyclass,
                       const uint8_t *in_wrapped, uint32_t in_len, uint32_t flags,
                       uint8_t *out_buf, uint32_t *out_len)
{
    (void)aks; (void)uc; (void)bag; (void)keyclass; (void)flags;
    if (!in_wrapped || in_len <= 8u || !out_len)
        return (int)0xe00002c2u;
    if (in_wrapped[0] != 'A' || in_wrapped[1] != 'K' || in_wrapped[2] != 'S' || in_wrapped[3] != 'W')
        return (int)0xe00002bcu;
    uint32_t plen = in_len - 8u;
    if (!out_buf) {
        *out_len = plen;
        return 0;
    }
    if (*out_len < plen)
        return (int)0xe00002c2u;
    uint32_t kc = (uint32_t)in_wrapped[4] | ((uint32_t)in_wrapped[5] << 8) |
                  ((uint32_t)in_wrapped[6] << 16) | ((uint32_t)in_wrapped[7] << 24);
    for (uint32_t i = 0; i < plen; i++)
        out_buf[i] = (uint8_t)(in_wrapped[8u + i] ^ (uint8_t)(0x5au ^ (kc * 17u + i * 31u)));
    *out_len = plen;
    return 0;
}

/* Every request of a program goes through 0x80fa204c (this, number, arguments).  We come first, let the original answer (exy_aks_original,
 * taps.S) and note number, program, answer and two plain numbers.  See aks_listen.h for what is never noted. */
#include "aks_listen.h"
struct aks_args { uint32_t version, selector, wake, *async, async_cnt; const uint64_t *scalar_in; uint32_t scalar_in_cnt; const void *in; uint32_t in_cnt; void *in_desc; uint64_t *scalar_out; uint32_t scalar_out_cnt; };   /* the start of IOExternalMethodArguments */
extern uint32_t exy_aks_original(void *aks, uint32_t sel, const struct aks_args *a, uint32_t r3);
static struct al_ring heard;
static uint32_t heard_lock;
#define proc_selfpid  ((uint32_t (*)(void))0x802a72c9)
#define proc_selfname ((void (*)(char *, int))0x802a7451)

/* The passcode (Run 283, passcode.h): our own answers to the requests that need the system key bag, which is number 0.
 * Apple's own rule is kept: only programs with the key store's permission (byte 0x8c of the connection) may lock, unlock or change. */
extern volatile uint32_t j3_passrec;
extern int j3_passrec_store(const uint8_t *rec);
#define aks_read_random ((void (*)(void *, uint32_t))0x800b1821)
#define aks_uptime      ((uint64_t (*)(void))0x800cb655)                                        /* mach_absolute_time */
#define aks_date        ((void (*)(uint32_t *, uint32_t *))0x8001e541)                          /* clock_get_calendar_microtime */
#define aks_osdata      ((void *(*)(const void *, uint32_t))0x80fb6a05)                         /* OSData::withBytes */
#define aks_hand_out    ((uint32_t (*)(void *, void *, struct aks_args *))0x80fa1c49)           /* data -> the caller's block, lets go of it */
#define aks_tell        ((void (*)(void *, int, uint32_t, uint32_t))0x80f9ff5d)                 /* 4: "bag 0 has changed" to who listens (j3probe.c) */
static void code_salt(uint8_t salt[16])
{
    /* This kernel starts with the same random numbers every time, so the moment is mixed in: the date to a microsecond and the running time. */
    struct sha c;
    struct { uint8_t r[32]; uint64_t t; uint32_t s, us; } m = { { 0 }, 0, 0, 0 };
    uint8_t o[32];
    aks_read_random(m.r, 32);
    m.t = aks_uptime();
    aks_date(&m.s, &m.us);
    sha_init(&c);
    sha_add(&c, code.rec, 512);
    sha_add(&c, (const uint8_t *)&m, sizeof(m));
    sha_end(&c, o);
    for (uint32_t i = 0; i < 16u; i++)
        salt[i] = o[i];
}
static int code_answer(uint8_t *aks, uint32_t sel, struct aks_args *a, uint32_t *ret)
{
    static const char blob[32] = "SM-J320FN: nothing is kept here";
    static uint32_t busy;
    struct pc_part part[2];
    uint8_t salt[16];
    void *od;
    if (!a || !(sel == 3u || sel == 7u || sel == 8u || sel == 9u || sel == 12u || sel == 14u || sel == 15u || sel == 32u || sel == 42u))
        return 0;
    if (sel == 14u ? a->scalar_in_cnt && (!a->scalar_in || (uint32_t)a->scalar_in[0]) : !a->scalar_in_cnt || !a->scalar_in || (int32_t)a->scalar_in[0] > 0)
        return 0;                       /* another key bag: Apple's code */
    if (sel == 14u) {
        if (!a->scalar_out || a->scalar_out_cnt < 1u)
            return 0;
        a->scalar_out[0] = 0;
        a->scalar_out_cnt = 1;
        *ret = 0;
        return 1;
    }
    if (sel == 7u) {
        if (code.kind != PR_REAL || !a->scalar_out || a->scalar_out_cnt < 1u)
            return 0;
        a->scalar_out[0] = code.locked ? 5u : 4u;
        *ret = 0;
        return 1;
    }
    if (!aks[0x8c]) {
        *ret = PC_DENIED;
        return 1;
    }
    if (sel == 8u || sel == 32u) {      /* lock; without a passcode as before */
        if (code.kind != PR_REAL)
            return 0;
        code.locked = 1;
        *ret = 0;
    } else if (sel == 3u) {             /* keybagd wants to put its bag into a file: a line of text, the record is somewhere else */
        od = aks_osdata(blob, sizeof(blob));
        *ret = od ? aks_hand_out(aks, od, a) : PC_IOERR;
        return 1;
    } else {
        if (__atomic_exchange_n(&busy, 1u, __ATOMIC_ACQUIRE)) {
            *ret = 0xe00002d5u;         /* another try is running on the other core */
            return 1;
        }
        *ret = PC_BADARG;
        if (a->in_desc || (a->in_cnt && !a->in))
            ;
        else if (sel == 15u) {
            if (pc_unpack((const uint8_t *)a->in, a->in_cnt, part, 2) && a->scalar_out && a->scalar_out_cnt >= 1u) {
                code_salt(salt);
                *ret = pc_change(&code, part[0], part[1], salt, j3_passrec_store);
                a->scalar_out[0] = passrec_word(code.rec, 20);
                a->scalar_out_cnt = 1;
            }
        } else if (sel == 42u) {
            if (pc_unpack((const uint8_t *)a->in, a->in_cnt, part, 1))
                *ret = pc_check(&code, part[0].p, part[0].n, 0);
        } else
            *ret = pc_check(&code, (const uint8_t *)a->in, a->in_cnt, 1);
        __atomic_store_n(&busy, 0u, __ATOMIC_RELEASE);
        if (*ret || sel == 42u)
            return 1;
    }
    if (*(void **)(aks + 0x78))
        aks_tell(*(void **)(aks + 0x78), 0, 4u, 0);
    return 1;
}

uint32_t exy_aks_request(void *aks, uint32_t sel, const struct aks_args *a, uint32_t r3)
{
    struct al_event e = { 0 };
    uint32_t i, ret;
    if (a && a->scalar_in && a->scalar_in_cnt <= 16u)
        for (i = 0; i < 2u && i < a->scalar_in_cnt; i++)
            e.a[i] = (uint32_t)a->scalar_in[i];     /* before the answer: the original may use the place */
    if (!code_answer((uint8_t *)aks, sel, (struct aks_args *)a, &ret))
        ret = exy_aks_original(aks, sel, a, r3);
    e.sel = sel;
    e.pid = proc_selfpid();
    e.ret = ret;
    proc_selfname(e.who, sizeof(e.who));
    if (__atomic_exchange_n(&heard_lock, 1u, __ATOMIC_ACQUIRE))
        heard.lost++;                   /* the other core is writing: never wait here */
    else {
        al_put(&heard, &e);
        __atomic_store_n(&heard_lock, 0u, __ATOMIC_RELEASE);
    }
    return ret;
}

/* For the graphics service (mali.c, request 56): the whole list.  Returns its size, 0 if there is no room. */
uint32_t j3_aks_heard(void *out, uint32_t room)
{
    uint32_t i;
    if (room < sizeof(heard))
        return 0;
    heard.record = j3_passrec;
    for (i = 0; i < sizeof(heard) / 4u; i++)
        ((uint32_t *)out)[i] = ((const volatile uint32_t *)&heard)[i];
    return sizeof(heard);
}
