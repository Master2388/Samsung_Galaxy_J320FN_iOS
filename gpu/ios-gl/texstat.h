/* Measurements for the 3D cities in Maps (Run 254): numbers about pictures and vertex data, never the pictures themselves. */
#include <stdint.h>

/* The mean step between neighbours in a row, in 1/16 of a grey level (a photo: high; a smear: near 0), and the mean value.  bpp bytes a point, the
 * first byte counts. */
static uint32_t ts_sharp(const uint8_t *p, uint32_t stride, uint32_t w, uint32_t h, uint32_t bpp, uint32_t *mean)
{
    uint32_t x, y, n = 0, sum = 0, diff = 0, dy = h > 64u ? h / 64u : 1u, m = w > 512u ? 512u : w;
    *mean = 0;
    if (!p || w < 2u || !h || !bpp)
        return 0;
    for (y = 0; y < h; y += dy) {
        const uint8_t *q = p + (uint64_t)y * stride + (uint64_t)((w - m) / 2u) * bpp;
        for (x = 1; x < m; x++) {
            int d = (int)q[x * bpp] - (int)q[(x - 1u) * bpp];
            diff += (uint32_t)(d < 0 ? -d : d);
            sum += q[x * bpp];
            n++;
        }
    }
    *mean = sum / n;
    return diff * 16u / n;
}

/* One number of a vertex, as the shader gets it.  GL's numbers for the types; 0 for one that is not known. */
static float ts_value(const uint8_t *p, uint32_t type, uint32_t norm, uint32_t i)
{
    float v;
    union { uint32_t u; float f; } c;
    uint32_t h;
    switch (type) {
    case 0x1400: v = (float)(int8_t)p[i]; return norm ? v / 127.0f : v;
    case 0x1401: v = (float)p[i]; return norm ? v / 255.0f : v;
    case 0x1402: v = (float)(int16_t)(p[i * 2u] | p[i * 2u + 1u] << 8); return norm ? v / 32767.0f : v;
    case 0x1403: v = (float)(uint16_t)(p[i * 2u] | p[i * 2u + 1u] << 8); return norm ? v / 65535.0f : v;
    case 0x1406: __builtin_memcpy(&c.u, p + i * 4u, 4); return c.f;
    case 0x140b: case 0x8d61:
        h = p[i * 2u] | (uint32_t)p[i * 2u + 1u] << 8;
        if (!(h & 0x7c00u))
            return (h & 0x8000u ? -1.0f : 1.0f) * (float)(h & 0x3ffu) / 16777216.0f;
        c.u = (h & 0x8000u) << 16 | ((h & 0x7fffu) << 13) + 0x38000000u;
        return c.f;
    }
    return 0.0f;
}
static uint32_t ts_size(uint32_t type)
{
    return type == 0x1400u || type == 0x1401u ? 1u : type == 0x1402u || type == 0x1403u || type == 0x140bu || type == 0x8d61u ? 2u : type == 0x1406u ? 4u : 0;
}
/* Smallest and largest of the first two numbers over n vertices. */
static void ts_range(const uint8_t *p, uint32_t type, uint32_t norm, uint32_t stride, uint32_t n, float lo[2], float hi[2])
{
    uint32_t i, k;
    for (k = 0; k < 2u; k++)
        for (i = 0; i < n; i++) {
            float v = ts_value(p + i * stride, type, norm, k);
            if (!i || v < lo[k]) lo[k] = v;
            if (!i || v > hi[k]) hi[k] = v;
        }
}

/* 1 the first `max` times that a key is seen; at most TS_KEYS keys */
#define TS_KEYS 96u
struct ts_seen { uint32_t key[TS_KEYS], count[TS_KEYS], n; };
static uint32_t ts_hash(uint32_t h, uint32_t v) { h = h * 0x01000193u + 0x9e3779b9u ^ v; h *= 0x85ebca6bu; return h ^ h >> 15; }
static int ts_new(struct ts_seen *s, uint32_t key, uint32_t max)
{
    uint32_t i;
    for (i = 0; i < s->n; i++)
        if (s->key[i] == key)
            return s->count[i]++ < max;
    if (s->n >= TS_KEYS)
        return 0;
    s->key[s->n] = key;
    s->count[s->n++] = 1;
    return 1;
}
