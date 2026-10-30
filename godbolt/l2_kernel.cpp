// Paste into https://godbolt.org  (C++, x86-64 gcc 13+ or clang 17+)
// Compiler flags (x86):   -O3 -std=gnu++20 -mavx2 -mfma
// Compiler flags (ARM64): -O3 -std=gnu++20     (pick an ARM64 gcc/clang)
//
// STEP 1: paste the whole content of include/distance_engine.hpp ABOVE this line
//         (delete the '#pragma once'), then keep the wrapper below.
//
// Look for:  vmovaps / vsubps / vfmadd231ps on ymm registers   (x86)
//            ldr q.. / fsub v.4s / fmla v.4s                    (ARM64 NEON)

extern "C" float l2_for_godbolt(const float* a, const float* b, unsigned long n) {
    return vdb::DistanceEngine::squared_l2(a, b, n);
}
