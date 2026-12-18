#pragma once
// Task 1.2 - DistanceEngine: auto-vectorized Squared Euclidean (L2) distance.
//
// Techniques used so GCC 13+/Clang 17+/MSVC can emit AVX2/FMA (x86_64) or
// NEON (ARM64) without any manual intrinsics:
//   1. __restrict__            -> the two inputs never overlap
//   2. std::assume_aligned<32> -> inputs are 32-byte aligned (aligned vector loads)
//   3. 4 independent accumulators (s0..s3), each holding 8 lanes
//                              -> no loop-carried dependency, hides FMA latency,
//                                 and each lane-array maps to one 256-bit register
//   4. remainder loop          -> arbitrary dimensions, zero out-of-bounds reads
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>

#if defined(_MSC_VER) && !defined(__clang__)
  #define VDB_RESTRICT __restrict
  #define VDB_FORCE_INLINE __forceinline
#else
  #define VDB_RESTRICT __restrict__
  #define VDB_FORCE_INLINE inline __attribute__((always_inline))
#endif

namespace vdb {

namespace detail {

inline constexpr std::size_t kLanes = 8;               // 8 floats = 256 bit
inline constexpr std::size_t kBlock = 4 * kLanes;      // 32 floats per iteration

template <bool Aligned>
VDB_FORCE_INLINE float squared_l2_kernel(const float* VDB_RESTRICT a,
                                         const float* VDB_RESTRICT b,
                                         std::size_t dim) noexcept {
    const float* VDB_RESTRICT pa = a;
    const float* VDB_RESTRICT pb = b;
    if constexpr (Aligned) {
        pa = std::assume_aligned<32>(a);
        pb = std::assume_aligned<32>(b);
    }

    // Four independent accumulators, 8 lanes each.
    float s0[kLanes] = {}, s1[kLanes] = {}, s2[kLanes] = {}, s3[kLanes] = {};

    std::size_t i = 0;
    const std::size_t main_end = dim - (dim % kBlock);  // never exceeds dim

    for (; i < main_end; i += kBlock) {
        for (std::size_t j = 0; j < kLanes; ++j) {
            const float d0 = pa[i + j] - pb[i + j];
            const float d1 = pa[i + kLanes + j] - pb[i + kLanes + j];
            const float d2 = pa[i + 2 * kLanes + j] - pb[i + 2 * kLanes + j];
            const float d3 = pa[i + 3 * kLanes + j] - pb[i + 3 * kLanes + j];
            s0[j] += d0 * d0;
            s1[j] += d1 * d1;
            s2[j] += d2 * d2;
            s3[j] += d3 * d3;
        }
    }

    // Tree reduction: combine accumulators, then horizontal sum of the lanes.
    float lane[kLanes];
    for (std::size_t j = 0; j < kLanes; ++j) lane[j] = (s0[j] + s1[j]) + (s2[j] + s3[j]);
    float sum = ((lane[0] + lane[4]) + (lane[1] + lane[5])) +
                ((lane[2] + lane[6]) + (lane[3] + lane[7]));

    // Remainder (< 32 elements): exact bounds, no over-read.
    for (; i < dim; ++i) {
        const float d = pa[i] - pb[i];
        sum += d * d;
    }
    return sum;
}

}  // namespace detail

class DistanceEngine {
public:
    static constexpr std::size_t kAlignment = 32;
    static constexpr std::size_t kFloatsPerAlign = kAlignment / sizeof(float);  // 8

    [[nodiscard]] static bool is_aligned(const void* p) noexcept {
        return (reinterpret_cast<std::uintptr_t>(p) % kAlignment) == 0;
    }

    // Row stride (in floats) that keeps every vector in a packed array 32-byte aligned.
    // Task 1.1 MmapArena should use this (and a 64-byte-aligned base) when storing vectors.
    [[nodiscard]] static constexpr std::size_t padded_dim(std::size_t dim) noexcept {
        return (dim + kFloatsPerAlign - 1) / kFloatsPerAlign * kFloatsPerAlign;
    }

    // Squared L2 = sum (a_i - b_i)^2.  No sqrt: ranking is unchanged.
    // PRECONDITION: a and b are 32-byte aligned (asserted in debug builds),
    //               and each points to at least `dim` valid floats.
    [[nodiscard]] static float squared_l2(const float* VDB_RESTRICT a,
                                          const float* VDB_RESTRICT b,
                                          std::size_t dim) noexcept {
        assert(is_aligned(a) && "DistanceEngine: vector 'a' is not 32-byte aligned");
        assert(is_aligned(b) && "DistanceEngine: vector 'b' is not 32-byte aligned");
        return detail::squared_l2_kernel<true>(a, b, dim);
    }

    // Same maths, no alignment requirement (safe fallback for arbitrary pointers).
    [[nodiscard]] static float squared_l2_unaligned(const float* VDB_RESTRICT a,
                                                    const float* VDB_RESTRICT b,
                                                    std::size_t dim) noexcept {
        return detail::squared_l2_kernel<false>(a, b, dim);
    }
};

}  // namespace vdb
