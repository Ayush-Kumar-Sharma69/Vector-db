
# Vector Database

A C++ vector database and search engine being developed as part of the project.

## Current Implementation

### Phase 0: Core Functionality
- VectorRecord / Metadata data structures
- SIFT `.fvecs` / `.ivecs` dataset loader
- Brute-force kNN search
- Squared L2 distance
- Recall@k validation

### Phase 1.1: MmapArena
- Memory-mapped arena implementation
- Memory alignment requirements
- Vector storage management

### Phase 1.2: DistanceEngine
- Header-only C++20 DistanceEngine
- Auto-vectorized squared L2 distance computation
- Centralized `vdb::DistanceEngine::squared_l2`
- CPU-specific optimization support
- Compiler vectorization reports

## Build

Configure:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build
```

Run tests:

```bash
cd build
ctest --output-on-failure
```

## Benchmark

Run the DistanceEngine benchmark:

```bash
./build/bench_distance
```

On Windows, run:

```powershell
.\build\bench_distance.exe
```

## Storage Contract

For MmapArena integration:

- Vectors must start on 32-byte boundaries (64-byte alignment is ideal).
- Use `DistanceEngine::padded_dim(dim)` to determine the per-vector stride.

## Verify Vectorization

See `godbolt/l2_kernel.cpp` or configure with:

```bash
cmake -S . -B build -DVDB_VEC_REPORT=ON
```

## Project Status

Phase 0, Phase 1.1 and Phase 1.2 implementations are being integrated.
