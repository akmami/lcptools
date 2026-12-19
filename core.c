#include "lps.h"

#define minimum(a, b) ((a) < (b) ? (a) : (b))

// Seeds for the label hash
#define LCP_LABEL_SEED_LO 42u
#define LCP_LABEL_SEED_HI 0x9747b28cu


#if LCP_LABEL_BITS != 0

static inline uint32_t rotl32(uint32_t x, int r) {
    return (x << r) | (x >> (32 - r));
}

/**
 * @brief MurmurHash3 x86_32 over four 32-bit words, with a configurable seed.
 *
 * The seed is what lets a 64-bit label be built from two independent runs of
 * this same function.
 */
static inline uint32_t hash4_label32(uint32_t seed, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3) {
    const uint32_t c1 = 0xcc9e2d51, c2 = 0x1b873593;
    uint32_t h1 = seed, k1;

    k1 = w0; k1 *= c1; k1 = rotl32(k1,15); k1 *= c2; h1 ^= k1; h1 = rotl32(h1,15); h1 = h1*5 + 0xe6546b64;
    k1 = w1; k1 *= c1; k1 = rotl32(k1,15); k1 *= c2; h1 ^= k1; h1 = rotl32(h1,15); h1 = h1*5 + 0xe6546b64;
    k1 = w2; k1 *= c1; k1 = rotl32(k1,15); k1 *= c2; h1 ^= k1; h1 = rotl32(h1,15); h1 = h1*5 + 0xe6546b64;
    k1 = w3; k1 *= c1; k1 = rotl32(k1,15); k1 *= c2; h1 ^= k1; h1 = rotl32(h1,15); h1 = h1*5 + 0xe6546b64;

    h1 ^= 16u;                 /* len */
    h1 ^= h1 >> 16; h1 *= 0x85ebca6b; h1 ^= h1 >> 13; h1 *= 0xc2b2ae35; h1 ^= h1 >> 16;
    return h1;
}

/**
 * @brief Computes a core's label from its three sub-labels and its distance.
 *
 * At LABEL=32 this is one MurmurHash3 x86_32 with the historical seed, so the
 * values are exactly what earlier versions produced.
 *
 * At LABEL=64 the label is two independent 32-bit chains laid side by side:
 *
 *   bits  0..31   fed by the low halves of the sub-labels   (LCP_LABEL_SEED_LO)
 *   bits 32..63   fed by the high halves                    (LCP_LABEL_SEED_HI)
 */
static inline lcp_label hash_label(lcp_label w0, lcp_label w1, lcp_label w2, lcp_label w3) {
#if LCP_LABEL_BITS == 64
    uint32_t lo = hash4_label32(LCP_LABEL_SEED_LO, (uint32_t)w0, (uint32_t)w1, (uint32_t)w2, (uint32_t)w3);
    uint32_t hi = hash4_label32(LCP_LABEL_SEED_HI, (uint32_t)(w0 >> 32), (uint32_t)(w1 >> 32), (uint32_t)(w2 >> 32), (uint32_t)w3);
    return ((lcp_label)hi << 32) | (lcp_label)lo;
#else
    return hash4_label32(LCP_LABEL_SEED_LO, (uint32_t)w0, (uint32_t)w1, (uint32_t)w2, (uint32_t)w3);
#endif
}

#endif

void init_core1(struct lps *cores, int index, const char *begin, lcp_pos distance, lcp_pos start_index, lcp_pos end_index) {
    uint64_t bit_rep = LCP_LEVEL1_TAG
        | ((uint64_t)(distance - 2) << LCP_LENGTH_SHIFT)
        | ((uint64_t)alphabet[(int)(*begin)] << (2u * LCP_SYMBOL_BITS))
        | ((uint64_t)alphabet[(int)(*(begin+distance-2))] << LCP_SYMBOL_BITS)
        | ((uint64_t)alphabet[(int)(*(begin+distance-1))]);

    (void)start_index;
    (void)end_index;
    LPS_SET_START(cores, index, start_index);
    LPS_SET_END(cores, index, end_index);
    LPS_SET_BIT_REP(cores, index, bit_rep);
    LPS_SET_LABEL(cores, index, (lcp_label)bit_rep);
    LPS_SET_BIT_SIZE(cores, index, LCP_SYMBOL_BITS * distance);
}

#if !LCP_ALPHABET_PROTEIN

void init_core2(struct lps *cores, int index, const char *begin, lcp_pos distance, lcp_pos start_index, lcp_pos end_index) {
    uint64_t bit_rep = LCP_LEVEL1_TAG
        | ((uint64_t)(distance - 2) << LCP_LENGTH_SHIFT)
        | ((uint64_t)rc_alphabet[(int)(*(begin))] << (2u * LCP_SYMBOL_BITS))
        | ((uint64_t)rc_alphabet[(int)(*(begin-distance+2))] << LCP_SYMBOL_BITS)
        | ((uint64_t)rc_alphabet[(int)(*(begin-distance+1))]);

    (void)start_index;
    (void)end_index;
    LPS_SET_START(cores, index, start_index);
    LPS_SET_END(cores, index, end_index);
    LPS_SET_BIT_REP(cores, index, bit_rep);
    LPS_SET_LABEL(cores, index, (lcp_label)bit_rep);
    LPS_SET_BIT_SIZE(cores, index, LCP_SYMBOL_BITS * distance);
}

#endif /* !LCP_ALPHABET_PROTEIN */

/*
 * `cores` may be `src` itself (in-place parsing), so every field is read from
 * `src` before anything is written to `cores`.
 */
void init_core3(struct lps *cores, int index, const struct lps *src, int begin, lcp_pos distance) {
    const int last = begin + (int)distance - 1;
    uint64_t bit_rep = 0;
    ubit_size bit_size = 0;

    for (int it = begin; it <= last; it++) {
        bit_size += LPS_BIT_SIZE(src, it);
    }

    ubit_size shift = 0;
    for (int it = last; begin <= it && shift + LPS_BIT_SIZE(src, it) <= 64; it--) {
        bit_rep |= (LPS_BIT_REP(src, it) << shift);
        shift += LPS_BIT_SIZE(src, it);
    }

    bit_rep = 0x7FFFFFFFFFFFFFFF & bit_rep;
    bit_size = minimum(bit_size, 63);

#if LCP_POS_BITS != 0
    lcp_pos start = LPS_START(src, begin);
    lcp_pos end = LPS_END(src, last);
#endif
#if LCP_LABEL_BITS != 0
    lcp_label label = hash_label(LPS_LABEL(src, begin), LPS_LABEL(src, last - 1), LPS_LABEL(src, last), (lcp_label)(distance - 2));
#endif

    LPS_SET_START(cores, index, start);
    LPS_SET_END(cores, index, end);
    LPS_SET_BIT_REP(cores, index, bit_rep);
    LPS_SET_LABEL(cores, index, label);
    LPS_SET_BIT_SIZE(cores, index, bit_size);
}

void init_core4(struct lps *cores, int index, ubit_size bit_size, uint64_t bit_rep, lcp_label label, lcp_pos start, lcp_pos end) {
    (void)label;
    (void)start;
    (void)end;
    LPS_SET_START(cores, index, start);
    LPS_SET_END(cores, index, end);
    LPS_SET_BIT_REP(cores, index, bit_rep);
    LPS_SET_LABEL(cores, index, label);
    LPS_SET_BIT_SIZE(cores, index, bit_size);
}

// prints one symbol, most significant bit first
static inline void print_symbol(uint64_t sym) {
    for (unsigned b = LCP_SYMBOL_BITS; b-- > 0; ) {
        printf("%" PRIu64 "", (uint64_t)((sym >> b) & 1ull));
    }
}

void print_core(const struct lps *cores, int index) {
    uint64_t bit_rep = LPS_BIT_REP(cores, index);

    if (bit_rep & LCP_LEVEL1_TAG) { // if printing 1-level cores
        uint64_t middle_count = mid_count(bit_rep);
        uint64_t first  = (bit_rep >> (2u * LCP_SYMBOL_BITS)) & LCP_SYMBOL_MASK;
        uint64_t middle = (bit_rep >> LCP_SYMBOL_BITS) & LCP_SYMBOL_MASK;
        uint64_t last   = bit_rep & LCP_SYMBOL_MASK;
        print_symbol(first);
        for (uint64_t i = 0; i < middle_count; i++) {
            print_symbol(middle);
        }
        print_symbol(last);
    } else {
        for (ubit_size bit = LPS_BIT_SIZE(cores, index); bit-- > 0; ) {
            printf("%" PRIu64 "", (uint64_t)((bit_rep >> bit) & 1ull));
        }
    }
}
