/**
 * @file core.h
 * @brief Core field types and bit-level helpers for bit-encoded LCP cores.
 *
 * This file declares the types of the per-core fields (`lcp_pos`, `lcp_label`,
 * `ubit_size`), the level 1 encoding constants, and the bit-level helpers used
 * to encode and compress cores. The cores themselves are stored column-wise in
 * `struct lps`; their storage, accessors, constructors, comparisons and
 * compression routines are declared in lps.h.
 *
 * Dependencies:
 * - Requires encoding.h and config.h for auxiliary data structures and utilities.
 *
 * @see encoding.h
 * @see lps.h
 *
 * @author Akmuhammet Ashyralyyev
 * @version 1.1
 * @date 2026-08-11
 *
 */

#ifndef CORE_H
#define CORE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "encoding.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> 
#include <inttypes.h>
#include <string.h>


typedef uint32_t ubit_size;

#define LCP_LEVEL1_TAG    0x8000000000000000ull
#define LCP_LEVEL1_MASK   0x7FFFFFFFFFFFFFFFull

#if LCP_SYMBOL_BITS == 8
#  define LCP_SYMBOL_MASK   (255ull)  // 0b11111111
#  define LCP_LENGTH_SHIFT  (24ull)
#elif LCP_SYMBOL_BITS == 2
#  define LCP_SYMBOL_MASK   (3ull)    // 0b11
#  define LCP_LENGTH_SHIFT  (6ull)
#else
#  define LCP_SYMBOL_MASK   ((1ull << LCP_SYMBOL_BITS) - 1)
#  define LCP_LENGTH_SHIFT  (LCP_SYMBOL_BITS * 3ull)
#endif

#if LCP_LABEL_BITS == 64
typedef uint64_t lcp_label;
#elif LCP_LABEL_BITS == 32
typedef uint32_t lcp_label;
#elif LCP_LABEL_BITS == 0
typedef uint32_t lcp_label;
#else
#error "LCP_LABEL_BITS must be 0, 32 or 64; regenerate config.h"
#endif

#if LCP_POS_BITS == 64
typedef uint64_t lcp_pos;
#elif LCP_POS_BITS == 32
typedef uint32_t lcp_pos;
#elif LCP_POS_BITS == 0
typedef uint32_t lcp_pos;
#else
#error "LCP_POS_BITS must be 0, 32 or 64; regenerate config.h"
#endif

/**
 * @brief Return the minimum of two ubit_size values.
 *
 * @param a First value.
 * @param b Second value.
 * @return The smaller of a and b.
 */
static inline ubit_size umin(ubit_size a, ubit_size b) { 
    return a < b ? a : b; 
}

/**
 * @brief Compute the bit-length of a 64-bit unsigned integer.
 *
 * Bit-length is defined as the position of the most significant set bit
 * (1-based). Returns 0 if x == 0.
 *
 * Uses __builtin_clzll for efficient leading-zero counting.
 *
 * @param x Input 64-bit unsigned integer.
 * @return Number of significant bits required to represent x.
 */
static inline ubit_size bitlen_u64(uint64_t x) {
    return x ? (ubit_size)(64u - (ubit_size)__builtin_clzll(x)) : 0u;
}

/**
 * @brief Compute the bit-length of x with a minimum result of 2.
 *
 * Ensures the returned bit-length is at least 2, even if x has fewer
 * significant bits (or is zero).
 *
 * @param x Input 64-bit unsigned integer.
 * @return max(bitlen_u64(x), 2).
 */
static inline ubit_size bitlen_min2(uint64_t x) {
    ubit_size bl = bitlen_u64(x);
    return bl < 2u ? 2u : bl;
}

/**
 * @brief Extract a 2-bit symbol from the low 6 bits of a packed value.
 *
 * The low 6 bits are interpreted as three 2-bit slots:
 *   k = 0 → rightmost 2 bits
 *   k = 1 → middle 2 bits
 *   k = 2 → leftmost 2 bits
 *
 * @param rep Packed representation.
 * @param k   Slot index (0–2).
 * @return The 2-bit symbol at slot k.
 */
static inline uint64_t sym2(uint64_t rep, unsigned k) {
    return k ? (rep >> k) & LCP_SYMBOL_MASK : rep & LCP_SYMBOL_MASK;
}

/**
 * @brief Extract the middle repetition count stored above the symbol field.
 *
 * The low LCP_LENGTH_SHIFT bits hold the three significant symbols; the count
 * occupies everything above them up to bit 62. The level 1 sentinel at bit 63
 * is masked off before shifting.
 *
 * @param rep Packed representation.
 * @return Middle repetition count.
 */
static inline uint64_t mid_count(uint64_t rep) {
    return (rep & LCP_LEVEL1_MASK) >> LCP_LENGTH_SHIFT;
}

/**
 * @brief Emit an encoded index-bit value based on symbol comparison.
 *
 * Computes:
 *   result = i + selected_bit or 2 + i + selected_bit, depending on 
 *  from where the bit is selected
 *
 * If the least significant bits of a2 and b2 differ, select (b2 & 1).
 * Otherwise, select ((b2 >> 1) & 1).
 *
 * @param a2 First 2-bit symbol.
 * @param b2 Second 2-bit symbol.
 * @param i  Base index multiplier.
 * @return Encoded value 2 + i plus chosen bit from b2.
 */
static inline uint64_t emit_idx_bit(uint64_t a2, uint64_t b2, uint64_t i) {
    unsigned k = (unsigned)__builtin_ctzll(a2 ^ b2);
    return i + 2ull * (uint64_t)k + ((b2 >> k) & 1ull);
}


#ifdef __cplusplus
}
#endif

#endif
