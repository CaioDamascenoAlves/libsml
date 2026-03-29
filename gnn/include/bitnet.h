#ifndef BITNET_H
#define BITNET_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Ternary weight encoding (2 bits per weight)
 *
 * Encoding: 0b00 = -1, 0b01 = 0, 0b10 = +1
 * 16 weights packed per uint32_t
 * log2(3) = 1.58 bits of information per weight
 */
#define BITNET_WEIGHTS_PER_U32 16
#define BITNET_BITS_PER_WEIGHT 2

/**
 * @brief Pack 16 ternary weights into a single uint32_t
 *
 * Each weight must be one of {-1, 0, +1}. Values outside this range
 * are treated as +1 (code 0b10). Two bits are used per weight.
 *
 * @param weights Array of 16 int8_t values in {-1, 0, +1}
 * @return Packed representation with 16 weights in 32 bits
 * @complexity O(1) - fixed 16 iterations
 */
uint32_t bitnet_pack16(const int8_t* weights);

/**
 * @brief Unpack 16 ternary weights from a single uint32_t
 *
 * Reverses bitnet_pack16(). Output values are in {-1, 0, +1}.
 *
 * @param packed Packed representation produced by bitnet_pack16()
 * @param out Output array of at least 16 int8_t elements
 * @complexity O(1) - fixed 16 iterations
 */
void bitnet_unpack16(uint32_t packed, int8_t* out);

/**
 * @brief Scalar dot product between packed ternary weights and int8 input
 *
 * Computes sum_i w_i * x_i where w_i in {-1, 0, +1} and x_i in int8.
 * Reference implementation without SIMD.
 *
 * @param packed_weights Packed ternary weight array (n/16 uint32_t elements)
 * @param input Input activation vector (n int8_t elements)
 * @param n Number of elements (must be multiple of 16)
 * @return Dot product as int32_t
 * @complexity O(n)
 */
int32_t bitnet_dot_scalar(const uint32_t* packed_weights, const int8_t* input, size_t n);

/**
 * @brief AVX2-accelerated dot product between packed ternary weights and int8 input
 *
 * Vectorized version of bitnet_dot_scalar() using 256-bit SIMD.
 * Requires AVX2 support (compile with -mavx2).
 *
 * @param packed_weights Packed ternary weight array (n/16 uint32_t elements)
 * @param input Input activation vector (n int8_t elements)
 * @param n Number of elements (must be multiple of 16)
 * @return Dot product as int32_t
 * @complexity O(n)
 */
int32_t bitnet_dot_avx2(const uint32_t* packed_weights, const int8_t* input, size_t n);

/**
 * @brief AVX2-accelerated matrix-vector multiplication with ternary weight matrix
 *
 * Computes output = W * input where W is a (rows x cols) ternary matrix
 * stored in packed format.
 *
 * @param packed_weights Packed weight matrix (rows * cols/16 uint32_t elements)
 * @param input Input vector (cols int8_t elements)
 * @param output Output vector (rows int32_t elements, caller-allocated)
 * @param rows Number of output rows
 * @param cols Number of input columns (must be multiple of 16)
 * @complexity O(rows * cols)
 */
void bitnet_matvec_avx2(const uint32_t* packed_weights, const int8_t* input,
                        int32_t* output, size_t rows, size_t cols);

/**
 * @brief Pack an int8 input vector into positive/negative bitmasks
 *
 * Produces two bitmasks per 64-element block:
 *   pos_mask bit i = 1 if input[i] > 0
 *   neg_mask bit i = 1 if input[i] < 0
 * Used for accelerated ternary dot product via popcount.
 *
 * @param input Input activation vector (n int8_t elements)
 * @param pos_mask Output positive bitmask array (n/64 uint64_t elements)
 * @param neg_mask Output negative bitmask array (n/64 uint64_t elements)
 * @param n Number of elements (must be multiple of 64)
 * @complexity O(n)
 */
void bitnet_pack_input(const int8_t* input, uint64_t* pos_mask,
                       uint64_t* neg_mask, size_t n);

#endif /* BITNET_H */
