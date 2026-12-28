/* The link to the phone's modem, as far as it can be written and tested without the modem.  Not used by any build yet.
 *
 * 1. The message ring: 8-byte messages in shared memory (Samsung's public kernel, drivers/sipc/smsg.c and sipc.c).
 *    1 KiB from us to the modem, 1 KiB back, then four counters.  Counters only grow; the place is counter % 128.
 * 2. Samsung's packets ("IPC 4.x"), which travel in the data channel spipe_lte: a 7-byte head and the data.
 *    Layout read from GetIpcMessage and IpcTxSetDeviceReady in the stock libsec-ril.so; no code taken from it.
 * Everything that comes from the modem is checked before it is used. */
#ifndef MODEMLINK_H
#define MODEMLINK_H
#include <stdint.h>
#include <string.h>

enum { ML_SLOTS = 128, ML_OPEN = 1, ML_CLOSE = 2, ML_DATA = 3, ML_EVENT = 4, ML_CMD = 5, ML_DONE = 6,
       ML_OPEN_MAGIC = 0xbeee, ML_CLOSE_MAGIC = 0xeddd, ML_CHANNELS = 26, ML_CH_PIPE = 4, ML_CH_TTY = 6 };
struct ml_msg { uint8_t channel, type; uint16_t flag; uint32_t value; };
struct ml_shared { struct ml_msg tx[ML_SLOTS], rx[ML_SLOTS]; volatile uint32_t tx_rd, tx_wr, rx_rd, rx_wr; };
_Static_assert(sizeof(struct ml_msg) == 8 && sizeof(struct ml_shared) == 2064, "layout of the shared memory");
#ifdef __arm__
#define ML_BARRIER() __asm__ volatile("dmb sy" ::: "memory")
#else
#define ML_BARRIER() __sync_synchronize()
#endif

/* 1 = sent, 0 = the ring is full, -1 = the counters make no sense */
static inline int ml_send(struct ml_shared *s, const struct ml_msg *m)
{
    uint32_t w = s->tx_wr, used = w - s->tx_rd;
    if (used > ML_SLOTS) return -1;
    if (used == ML_SLOTS) return 0;
    s->tx[w % ML_SLOTS] = *m; ML_BARRIER();
    s->tx_wr = w + 1; ML_BARRIER();
    return 1;
}
/* 1 = one message, 0 = nothing there, -1 = the counters make no sense, -2 = skipped a message with an unknown channel or kind */
static inline int ml_recv(struct ml_shared *s, struct ml_msg *m)
{
    uint32_t r = s->rx_rd, there = s->rx_wr - r;
    if (there > ML_SLOTS) return -1;
    if (!there) return 0;
    ML_BARRIER(); *m = s->rx[r % ML_SLOTS]; ML_BARRIER();
    s->rx_rd = r + 1;
    return m->channel < ML_CHANNELS && m->type && m->type <= 15 ? 1 : -2;
}

enum { SI_HEAD = 7, SI_MAX = 0x2000 };                                       /* the stock library cuts at 0x2000 */
enum { SI_EXEC = 1, SI_GET, SI_SET, SI_CONFIRM, SI_EVENT };                  /* kinds from us */
enum { SI_INDICATION = 1, SI_RESPONSE, SI_NOTICE };                          /* kinds from the modem */
struct si_head { uint16_t len; uint8_t mseq, aseq, group, index, kind; };

/* writes one packet; returns its length, 0 if it does not fit */
static inline unsigned si_put(uint8_t *out, unsigned room, uint8_t seq, uint8_t group, uint8_t index, uint8_t kind, const void *data, unsigned n)
{
    unsigned len = SI_HEAD + n;
    if (n > SI_MAX - SI_HEAD || len > room) return 0;
    out[0] = (uint8_t)len; out[1] = (uint8_t)(len >> 8); out[2] = seq; out[3] = 0; out[4] = group; out[5] = index; out[6] = kind;
    if (n) memcpy(out + SI_HEAD, data, n);
    return len;
}
/* The channel is a stream: a packet can come in pieces, or several at once. */
struct si_stream { unsigned have, lost; uint8_t buf[SI_MAX]; };
typedef void (*si_fn)(void *arg, const struct si_head *h, const uint8_t *data, unsigned n);
/* returns the number of packets handed on, -1 if the stream made no sense and was thrown away */
static inline int si_feed(struct si_stream *s, const uint8_t *in, unsigned n, si_fn fn, void *arg)
{
    int got = 0;
    while (n) {
        unsigned want = s->have < 2 ? 2 : (unsigned)(s->buf[0] | s->buf[1] << 8), take = want - s->have;
        if (take > n) take = n;
        memcpy(s->buf + s->have, in, take); s->have += take; in += take; n -= take;
        if (s->have < 2) break;
        want = (unsigned)(s->buf[0] | s->buf[1] << 8);
        if (want < SI_HEAD || want > SI_MAX) { s->have = 0; s->lost++; return -1; }
        if (s->have == want) {
            struct si_head h = { (uint16_t)want, s->buf[2], s->buf[3], s->buf[4], s->buf[5], s->buf[6] };
            s->have = 0; got++; fn(arg, &h, s->buf + SI_HEAD, want - SI_HEAD);
        }
    }
    return got;
}
#endif
