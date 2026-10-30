// Release benchmark: DistanceEngine vs a naive scalar baseline.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

#include "aligned_buffer.hpp"
#include "distance_engine.hpp"

#if defined(_MSC_VER) && !defined(__clang__)
  #define VDB_NOINLINE __declspec(noinline)
#else
  #define VDB_NOINLINE __attribute__((noinline))
#endif

// Naive baseline: one running sum. Without -ffast-math the compiler is NOT
// allowed to reorder the additions, so this stays scalar (the "before" picture).
VDB_NOINLINE static float naive_l2(const float* a, const float* b, std::size_t n) {
    float s = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const float d = a[i] - b[i];
        s += d * d;
    }
    return s;
}

template <class F>
static double time_ns_per_call(F&& fn, std::size_t calls_per_run, int runs) {
    double best = 1e300;
    for (int r = 0; r < runs; ++r) {
        const auto t0 = std::chrono::steady_clock::now();
        fn();
        const auto t1 = std::chrono::steady_clock::now();
        const double ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
        best = std::min(best, ns / static_cast<double>(calls_per_run));
    }
    return best;
}

int main() {
    const std::size_t dims[] = {128, 768, 1536};


    std::printf("%-8s %14s %14s %10s\n", "dim", "naive ns/call", "engine ns/call", "speedup");

    for (std::size_t dim : dims) {
        const std::size_t stride = vdb::DistanceEngine::padded_dim(dim);
                const std::size_t num_vectors = std::max<std::size_t>(8, (256 * 1024) / (stride * sizeof(float)));
        const int repeats = static_cast<int>(400000 / num_vectors);
        vdb::AlignedBuffer data(num_vectors * stride), query(stride);

        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(-1.f, 1.f);
        for (std::size_t i = 0; i < data.size(); ++i) data[i] = dist(rng);
        for (std::size_t i = 0; i < stride; ++i) query[i] = dist(rng);

        volatile float sink = 0.f;
        const std::size_t calls = num_vectors * repeats;

        auto run_naive = [&] {
            float acc = 0.f;
            for (int r = 0; r < repeats; ++r)
                for (std::size_t v = 0; v < num_vectors; ++v)
                    acc += naive_l2(query.data(), data.data() + v * stride, dim);
            sink = acc;
        };
        auto run_engine = [&] {
            float acc = 0.f;
            for (int r = 0; r < repeats; ++r)
                for (std::size_t v = 0; v < num_vectors; ++v)
                    acc += vdb::DistanceEngine::squared_l2(query.data(), data.data() + v * stride, dim);
            sink = acc;
        };

        run_naive(); run_engine();  // warm-up
        const double n_ns = time_ns_per_call(run_naive, calls, 15);
        const double e_ns = time_ns_per_call(run_engine, calls, 15);
        std::printf("%-8zu %14.1f %14.1f %9.2fx\n", dim, n_ns, e_ns, n_ns / e_ns);
    }
    return 0;
}
