# Vector DB - Task 1.2: DistanceEngine (Squared L2, auto-vectorized)

Header-only C++20. Everything in the database that needs a distance calls
`vdb::DistanceEngine::squared_l2` - no raw distance loops elsewhere.

## Build & test
    cmake --preset asan    && cmake --build --preset asan    && ctest --preset asan
    cmake --preset release && cmake --build --preset release && ./build/release/bench_distance

## Storage contract (for Task 1.1 MmapArena)
Vectors must start on 32-byte boundaries (64 ideal). Use
`DistanceEngine::padded_dim(dim)` as the per-vector stride.

## Verify vectorization
See `godbolt/l2_kernel.cpp`, or build with `-DVDB_VEC_REPORT=ON`.
