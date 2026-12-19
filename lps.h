/**
 * @file lps.h
 * @brief Defines the lps struct and its associated methods for handling locally consistent
 * parsing (LCP) of strings.
 *
 * The lps struct is responsible for performing LCP operations on input strings, constructing
 * cores, and supporting functionalities like parsing, compression (deepening), and memory
 * usage calculations. It includes methods for reading and writing the data to files as well
 * as deepening the LCP to higher levels of compression.
 *
 * The lps struct leverages various helper classes like core, encoding, and hash to manage the
 * string data and its compressed forms. Additionally, it supports both standard and
 * reverse-complement parsing for specialized string handling in bioinformatics and other fields.
 *
 * Key functionalities include:
 * - Parsing an input string or file to extract LCP cores.
 * - Performing multi-level compression of LCP cores (deepening).
 * - Saving and loading LCP cores from files.
 * - Calculating memory usage of the constructed LCP structure.
 *
 * Dependencies:
 * - Requires core.h, encoding.h, and config.h, for auxiliary data structures and utilities.
 *
 * Example usage:
 * @code
 *   const char *sequence = "AGCTAGCTAG";
 *   struct lps lps_obj;
 *   init_lps(&lps_obj, sequence, 10);
 *   lps_deepen1(&lps_obj);
 *   free_lps(&lps_obj);
 * @endcode
 *
 * @see core.h
 * @see encoding.h
 * @see config.h
 *
 * @struct lps
 *
 * @author Akmuhammet Ashyralyyev
 * @version 1.1
 * @date 2026-08-11
 *
 */


#ifndef LPS_H
#define LPS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "core.h"
#include "encoding.h"
#include "config.h"
#include <pthread.h>
#include <stdio.h>
#include <math.h>


/**
 * Cores are stored column-wise: one array per field, all indexed by the core
 * index. Core i is (starts[i], ends[i], bit_reps[i], labels[i], bit_sizes[i]).
 * Arrays whose field is compiled out (POS=0, LABEL=0) are not present.
 */
struct lps {
    int level;
    int size;
#if LCP_POS_BITS != 0
    lcp_pos *starts;        // start offset of each core within string
    lcp_pos *ends;          // end offset of each core within string
#endif
    uint64_t *bit_reps;     // constrainted bit representation of each core
#if LCP_LABEL_BITS != 0
    lcp_label *labels;      // label of each core, computed from either base alphabet or sub-labels
#endif
    ubit_size *bit_sizes;   // number of bits stored in each bit_rep
};

/*
 * Accessors for the fields of core i of an lps. The getters are lvalues.
 * Getters of a compiled-out field are not defined, so using one is a compile
 * error; the matching setters expand to nothing and do not evaluate `v`.
 */
#define LPS_BIT_REP(l, i)           ((l)->bit_reps[(i)])
#define LPS_BIT_SIZE(l, i)          ((l)->bit_sizes[(i)])
#define LPS_SET_BIT_REP(l, i, v)    ((l)->bit_reps[(i)] = (v))
#define LPS_SET_BIT_SIZE(l, i, v)   ((l)->bit_sizes[(i)] = (v))

#if LCP_POS_BITS != 0
#define LPS_START(l, i)             ((l)->starts[(i)])
#define LPS_END(l, i)               ((l)->ends[(i)])
#define LPS_SET_START(l, i, v)      ((l)->starts[(i)] = (v))
#define LPS_SET_END(l, i, v)        ((l)->ends[(i)] = (v))
#else
#define LPS_SET_START(l, i, v)      ((void)0)
#define LPS_SET_END(l, i, v)        ((void)0)
#endif

#if LCP_LABEL_BITS != 0
#define LPS_LABEL(l, i)             ((l)->labels[(i)])
#define LPS_SET_LABEL(l, i, v)      ((l)->labels[(i)] = (v))
#else
#define LPS_SET_LABEL(l, i, v)      ((void)0)
#endif

// ---------------------------------------------------------------------------
// Per-core operations (implemented in core.c)
// ---------------------------------------------------------------------------

/**
 * @brief Initializes a core structure with the provided string data and index range.
 * 
 * This function processes a given substring starting at `begin` with a specified 
 * distance (length of the substring) and assigns start and end indices for tracking.
 * 
 * @param cores The lps whose core at `index` is initialized.
 * @param index Index of the core to initialize.
 * @param begin Pointer to the start of the string data.
 * @param distance Length of the substring to process.
 * @param start_index Start index of the substring within the data.
 * @param end_index End index of the substring within the data.
 */
void init_core1(struct lps *cores, int index, const char *begin, lcp_pos distance, lcp_pos start_index, lcp_pos end_index);

#if !LCP_ALPHABET_PROTEIN

/**
 * @brief Initializes a core structure with the provided string data and index range.
 * 
 * Similar to `init_core1`, but initalizes the core structure with reverse complement
 * alphabet encoding.
 * 
 * @param cores The lps whose core at `index` is initialized.
 * @param index Index of the core to initialize.
 * @param begin Pointer to the start of the string data.
 * @param distance Length of the substring to process.
 * @param start_index Start index of the substring within the data.
 * @param end_index End index of the substring within the data.
 */
void init_core2(struct lps *cores, int index, const char *begin, lcp_pos distance, lcp_pos start_index, lcp_pos end_index);

#endif

/**
 * @brief Initializes a core structure by combining data from other core structures.
 * 
 * This function initializes a new core structure (`cr`) using a sequence of 
 * `core` objects starting from `begin` with the specified `distance` (number 
 * of `core` objects to process).
 * 
 * @param cores The lps whose core at `index` is initialized.
 * @param index Index of the core to initialize.
 * @param src The lps holding the cores to combine (may be `cores` itself).
 * @param begin Index of the first core to combine in `src`.
 * @param distance Number of cores to combine.
 */
void init_core3(struct lps *cores, int index, const struct lps *src, int begin, lcp_pos distance);

/**
 * @brief Directly initializes a core structure with precomputed representation and metadata.
 * 
 * This function allows the initialization of a core structure when the bit 
 * representation, bit size, and label are already computed. Useful for 
 * deserializing or cloning a core structure.
 * 
 * @param cores The lps whose core at `index` is initialized.
 * @param index Index of the core to initialize.
 * @param bit_size Size of the bit representation in bits.
 * @param bit_rep Pointer to the precomputed bit representation array.
 * @param label Unique label assigned to the core structure.
 * @param start Start index of the substring or sequence represented by the core.
 * @param end End index of the substring or sequence represented by the core.
 */
void init_core4(struct lps *cores, int index, ubit_size bit_size, uint64_t bit_rep, lcp_label label, lcp_pos start, lcp_pos end);

/**
 * @brief Output the bit representation of a `core` object.
 *
 * This function iterates over the bits in the `core` object and outputs
 * them to the given output stream. It prints each bit as either 0 or 1,
 * starting from the most significant bit to the least significant bit.
 *
 * @param cores The lps holding the core.
 * @param index Index of the core to output.
 */
void print_core(const struct lps *cores, int index);

// core comparison operator implementation

/**
 * @brief Operator overload for equality comparison between two `core`
 * objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the two objects are equal, 0 otherwise.
 */
static inline int core_eq(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) == LPS_BIT_REP(rhs, j);
}

/**
 * @brief Operator overload for greater-than comparison between two `core`
 * objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the left-hand object is greater, 0 otherwise.
 */
static inline int core_neq(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) != LPS_BIT_REP(rhs, j);
}

/**
 * @brief Operator overload for smaller-than comparison between two `core`
 * objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the left-hand object is smaller, 0 otherwise.
 */
static inline int core_gt(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) > LPS_BIT_REP(rhs, j);
}

/**
 * @brief Operator overload for not-equal-to comparison between two `core`
 * objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the two objects are not equal, 0 otherwise.
 */
static inline int core_lt(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) < LPS_BIT_REP(rhs, j);
}

/**
 * @brief Operator overload for greater-than-or-equal-to comparison between
 * two `core` objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the left-hand object is greater than or equal, 0 otherwise.
 */
static inline int core_geq(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) >= LPS_BIT_REP(rhs, j);
}

/**
 * @brief Operator overload for smaller-than-or-equal-to comparison between
 * two `core` objects.
 *
 * @param lhs The lps holding the left-hand side core.
 * @param i Index of the left-hand side core.
 * @param rhs The lps holding the right-hand side core.
 * @param j Index of the right-hand side core.
 * @return 1 if the left-hand object is smaller than or equal, 0 otherwise.
 */
static inline int core_leq(const struct lps *lhs, int i, const struct lps *rhs, int j) {
    return LPS_BIT_REP(lhs, i) <= LPS_BIT_REP(rhs, j);
}

/**
 * @brief Perform level-1 compression of two adjacent cores.
 *
 * Implements the 3-symbol + middle-count encoding scheme.
 * The caller guarantees that both `left` and `right` are already
 * level-1 encoded.
 *
 * The function compares corresponding components of the packed
 * representations in the following priority order:
 *
 *   1. Rightmost 2-bit symbol (L3 vs R3)
 *   2. Leftmost 2-bit symbol (L2 vs R2)
 *   3. Middle repetition count (Lm vs Rm)
 *      - If counts differ, performs a boundary comparison:
 *          • If Lm < Rm: compare L1 with R2
 *          • Otherwise:  compare L2 with R1
 *        The emitted index depends on the smaller count.
 *   4. Final 2-bit symbol (L1 vs R1)
 *   5. If all components match, emit a “same” encoding.
 *
 * In each mismatch case, the emitted value is:
 *
 *     out = 2 * index + selected_bit
 *
 * where the selected bit is derived from the compared 2-bit symbols.
 *
 * Side effects:
 *   - Overwrites the right core's bit_rep with the compressed result.
 *   - Updates the right core's bit_size to bitlen_min2(out).
 *   - Propagates the left core's start into the right core's start.
 *
 * @param src    The lps holding the left core (read-only).
 * @param left   Index of the left core in `src` (level-1 encoded).
 * @param dst    The lps holding the right core (may be `src`).
 * @param right  Index of the right core in `dst` (level-1 encoded, updated in place).
 */
static inline void core_compress_level1(const struct lps *src, int left, struct lps *dst, int right) {
    uint64_t L = LPS_BIT_REP(src, left);
    uint64_t R = LPS_BIT_REP(dst, right);

    uint64_t L3 = sym2(L, 0), L2 = sym2(L, LCP_SYMBOL_BITS), L1 = sym2(L, 2u * LCP_SYMBOL_BITS);
    uint64_t R3 = sym2(R, 0), R2 = sym2(R, LCP_SYMBOL_BITS), R1 = sym2(R, 2u * LCP_SYMBOL_BITS);

    uint64_t Lm = mid_count(L);
    uint64_t Rm = mid_count(R);

    uint64_t out;

    if (L3 != R3) {
        // base = 0 (2*i with i=0)
        out = emit_idx_bit(L3, R3, 0);
        LPS_SET_BIT_REP(dst, right, out);
        LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    }
    else if (L2 != R2) {
        // Your original used base=4/6 -> i=2 (since 2*i = 4)
        out = emit_idx_bit(L2, R2, 2u * LCP_SYMBOL_BITS);
        LPS_SET_BIT_REP(dst, right, out);
        LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    }
    else if (Lm != Rm) {
        // Preserve your “compare across boundary depending on which count is smaller”
        if (Lm < Rm) {
            // compare left L1 with right R2; index = Lm + 1
            out = emit_idx_bit(L1, R2, 2u * LCP_SYMBOL_BITS * (Lm + 1));
        } else {
            // compare left L2 with right R1; index = Rm + 1
            out = emit_idx_bit(L2, R1, 2u * LCP_SYMBOL_BITS * (Rm + 1));
        }
        LPS_SET_BIT_REP(dst, right, out);
        LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    }
    else if (L1 != R1) {
        // left mismatch: index = Lm + 1
        out = emit_idx_bit(L1, R1, 2u * LCP_SYMBOL_BITS * (Lm + 1));
        LPS_SET_BIT_REP(dst, right, out);
        LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    }
    else {
        // same
        out = 2ull * (uint64_t)LPS_BIT_SIZE(dst, right);
        LPS_SET_BIT_REP(dst, right, out);
        LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    }

    LPS_SET_START(dst, right, LPS_START(src, left));
}

/**
 * @brief Perform upper-level compression via bounded first-difference encoding.
 *
 * The caller guarantees that both `left` and `right` are already
 * upper-level encoded.
 *
 * The algorithm:
 *
 *   1. Compute a comparison bound:
 *        bound = min(left->bit_size, right->bit_size, 64).
 *
 *   2. If the bit representations are identical:
 *        idx = bound.
 *      Otherwise:
 *        - Compute x = left->bit_rep ^ right->bit_rep.
 *        - Find the least significant differing bit:
 *              idx = ctz(x).
 *        - Clamp idx to `bound`.
 *
 *   3. Emit:
 *        out = 2 * idx + bit_at_idx(right)
 *
 *      where bit_at_idx(right) is the bit of right->bit_rep at position idx.
 *
 * Side effects:
 *   - Overwrites the right core's bit_rep with the compressed result.
 *   - Updates the right core's bit_size to bitlen_min2(out).
 *   - Propagates the left core's start into the right core's start.
 *
 * This encoding effectively captures the first differing bit
 * (from the least significant side), bounded by the smaller size.
 *
 * @param src    The lps holding the left core (read-only).
 * @param left   Index of the left core in `src` (upper-level encoded).
 * @param dst    The lps holding the right core (may be `src`).
 * @param right  Index of the right core in `dst` (upper-level encoded, updated in place).
 */
static inline void core_compress_upper(const struct lps *src, int left, struct lps *dst, int right) {
    uint64_t L = LPS_BIT_REP(src, left);
    uint64_t R = LPS_BIT_REP(dst, right);
    ubit_size bound = umin(LPS_BIT_SIZE(dst, right), umin(LPS_BIT_SIZE(src, left), 64u));

    ubit_size idx;
    if (L == R) {
        idx = bound;
    } else {
        uint64_t x = L ^ R;   // nonzero here
        idx = (ubit_size)__builtin_ctzll(x);
        idx = umin(idx, bound);
    }

    uint64_t out = 2ull * (uint64_t)idx + ((R >> idx) & 1ull);
    LPS_SET_BIT_REP(dst, right, out);
    LPS_SET_BIT_SIZE(dst, right, bitlen_min2(out));
    LPS_SET_START(dst, right, LPS_START(src, left));
}

// ---------------------------------------------------------------------------
// lps operations (implemented in lps.c)
// ---------------------------------------------------------------------------

/**
 * @brief Constructs an lps object from a string.
 * 
 * @param lps_ptr The `lps` object that will be initialized
 * @param str The input string to be parsed.
 * @param len The length of the string to be parsed.
 */
void init_lps(struct lps *lps_ptr, const char *str, int len);

/**
 * @brief Constructs an lps object from a string.
 * 
 * @param lps_ptr The `lps` object that will be initialized
 * @param str The input string to be parsed.
 * @param len The length of the string to be parsed.
 * @param offset The length of the offset in which each index will be shifted.
 */
void init_lps_offset(struct lps *lps_ptr, const char *str, int len, uint64_t offset);

#if !LCP_ALPHABET_PROTEIN

/**
 * @brief Constructs an lps object from a string, with reverse complement
 * transformation.
 * 
 * @param lps_ptr The `lps` object that will be initialized
 * @param str The input string to be parsed.
 * @param len The length of the string to be parsed.
 */
void init_lps2(struct lps *lps_ptr, const char *str, int len);

#endif
/**
 * @brief Initializes an lps object by reading its contents from a binary file.
 *
 * This function reads the level and size of the `lps` object from the provided file, 
 * allocates memory for the core field arrays if necessary, and then reads each array. 
 * If any error occurs during reading, it will print an error message and terminate 
 * the program or return control, depending on error-handling strategy.
 *
 * @param lps_ptr The `lps` object that will be initialized
 * @param in File pointer to the binary file containing the serialized lps data.
 * 
 * @note The caller must ensure that the `FILE *in` is a valid and open binary file 
 *       for reading. The function will allocate memory for the field arrays if 
 *       `lps_ptr->size > 0`. The caller is responsible for freeing this memory later.
 */
void init_lps3(struct lps *lps_ptr, FILE *in);

#if LCP_POS_BITS != 0

/**
 * @brief Constructs an lps object from a string, using split and merge paradigm.
 * The give string will be roughly split into the length of `chunk_size`
 * and processed independently. The final cores will be merged into a single array.
 * 
 * @param lps_ptr The `lps` object that will be initialized
 * @param str The input string to be parsed.
 * @param len The length of the string to be parsed.
 * @param chunk_size The length of the chunks to be processed.
 */
void init_lps4(struct lps *lps_ptr, const char *str, int len, int lcp_level, int chunk_size);

#endif 

/**
 * @brief Destructor for the lps object. Frees the dynamically allocated core field arrays.
 */
void free_lps(struct lps *lps_ptr);

/**
 * @brief Serializes and writes an lps object to a binary file.
 *
 * This function writes the level, size, and all core field arrays of the `lps` object 
 * to the specified binary file. Each field array (starts, ends, bit_reps, labels,
 * bit_sizes; compiled-out fields skipped) is written sequentially to the file. The resulting file can later be read to 
 * reconstruct the `lps` object.
 *
 * @param lps_ptr The `lps` object that will be initialized
 * @param out File pointer to the binary file where the lps data will be written.
 * 
 * @note The caller must ensure that the `FILE *out` is a valid and open binary file 
 *       for writing. If the file cannot be written to, the function behavior is undefined.
 */
void write_lps(struct lps *lps_ptr, FILE *out);

/**
 * @brief Calculates and returns the memory size used by the `lps` structure.
 *
 * @return The memory size (in bytes) used by the `lps` structure.
 */
int64_t lps_memsize(const struct lps *lps_ptr);

/**
 * @brief Deepens the compression level of the LCP structure. This method compresses the
 * existing cores and finds new cores.
 *
 * @param lps_ptr The `lps` object that will be parsed over.
 * @return 1 if successful in deepening the structure, 0 otherwise.
 */
int lps_deepen1(struct lps *lps_ptr);

/**
 * @brief Deepens the compression level of the LCP structure to a specific level.
 *
 * @param lps_ptr The `lps` object that will be parsed over.
 * @param lcp_level The target compression level to deepen to.
 * @return 1 if deepening was successful, 0 otherwise.
 */
int lps_deepen(struct lps *lps_ptr, int lcp_level);

/**
 * @brief Deepens the compression level of the LCP structure in parallel. This method 
 * compresses the existing cores and finds new cores.
 *
 * @param lps_ptr The `lps` object that will be parsed over.
 * @param thread_number The number of theads to run the DCT.
 * @return 1 if successful in deepening the structure, 0 otherwise.
 */
int lps_deepen1_parallel(struct lps *lps_ptr, int thread_number);

/**
 * @brief Deepens the compression level of the LCP structure to a specific level in threads.
 *
 * @param lps_ptr The `lps` object that will be parsed over.
 * @param lcp_level The target compression level to deepen to.
 * @param thread_number The number of theads to run the DCT.
 * @return 1 if deepening was successful, 0 otherwise.
 */
int lps_deepen_parallel(struct lps *lps_ptr, int lcp_level, int thread_number);

/**
 * @brief Outputs the representation of a `lcp` pointer.
 *
 * This function iterates over the cores in the `cores` array and outputs them.
 * It prints each cores as bit representation, after initially printing the LCP level.
 *
 * @param lps_ptr A pointer to the `lps` object to be output.
 */
void print_lps(const struct lps *lps_ptr);

/**
 * @brief Equality operator for comparing two lcp::lps objects.
 *
 * This function compares the sizes of the core arrays of both objects, and then
 * compares each core element by dereferencing the core pointers. If all elements match,
 * the function returns true; otherwise, it returns false.
 *
 * @param lhs The left-hand side lps object to compare.
 * @param rhs The right-hand side lps object to compare.
 * @return 1 if both lps objects are equal, 0 otherwise.
 */
int lps_eq(const struct lps *lhs, const struct lps *rhs);

/**
 * @brief Inequality operator for comparing two lcp::lps objects.
 *
 * This function first checks if the sizes of the core arrays are different.
 * If they are, the objects are not equal. It then checks each core element.
 * If any element is different, the function returns true; otherwise, it returns false.
 *
 * @param lhs The left-hand side lps object to compare.
 * @param rhs The right-hand side lps object to compare.
 * @return 1 if the lps objects are not equal, 0 otherwise.
 */
int lps_neq(const struct lps *lhs, const struct lps *rhs);


#ifdef __cplusplus
}
#endif

#endif
