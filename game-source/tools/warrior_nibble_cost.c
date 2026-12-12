/* Host only. Count the exact number of bytes in encode_nibbles(a XOR b).
 * Each nonzero nibble is a literal. Runs of zero nibbles cost 2, 4 or 5
 * commands according to their length. Cache the interior cost for every
 * pattern of 16 nibbles, merging empty runs across word boundaries. */
#include <stdint.h>
#include <string.h>

typedef struct { unsigned char head, tail, cost; } Pattern;
static Pattern patterns[65536];

static unsigned gap(unsigned n) {
    return n == 0 ? 0 : n < 15 ? 2 : n < 271 ? 4 : 5;
}

void init_patterns(void) {
    for (unsigned x = 1; x < 65536; ++x) {
        unsigned h = __builtin_ctz(x), t = __builtin_clz(x) - 16;
        unsigned len = 0, run = 0;
        for (unsigned i = h; i < 16 - t; ++i) {
            if ((x >> i) & 1) {
                len += 1 + gap(run);
                run = 0;
            } else {
                ++run;
            }
        }
        patterns[x] = (Pattern){ h, t, len };
    }
}

static unsigned mask(uint64_t x) {
    x |= x >> 1;
    x |= x >> 2;
    x &= 0x1111111111111111ULL;
    x = (x | (x >> 3)) & 0x0303030303030303ULL;
    x = (x | (x >> 6)) & 0x000f000f000f000fULL;
    x = (x | (x >> 12)) & 0x000000ff000000ffULL;
    return (unsigned)(x | (x >> 24)) & 65535;
}

unsigned nibble_cost(const uint8_t *a, const uint8_t *b) {
    unsigned cost = 0, run = 0;
    for (unsigned i = 0; i < 2048; i += 8) {
        uint64_t left, right;
        memcpy(&left, a + i, 8);
        memcpy(&right, b + i, 8);
        if (left == right) {
            run += 16;
            continue;
        }
        Pattern p = patterns[mask(left ^ right)];
        cost += gap(run + p.head) + p.cost;
        run = p.tail;
    }
    return (cost + gap(run) + 1) >> 1;
}

void cost_matrix(unsigned n, const uint8_t *data, uint16_t *out) {
    for (unsigned i = 0; i < n; ++i)
        for (unsigned j = 0; j < i; ++j)
            out[j*n+i] = out[i*n+j] = nibble_cost(data + 2048*i, data + 2048*j);
}
