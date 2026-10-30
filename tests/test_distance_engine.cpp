#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

#include "aligned_buffer.hpp"
#include "distance_engine.hpp"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, ...)                                                        \
    do {                                                                        \
        ++g_checks;                                                             \
        if (!(cond)) {                                                          \
            ++g_failures;                                                       \
            std::printf("FAIL %s:%d  %s  ", __FILE__, __LINE__, #cond);         \
            std::printf(__VA_ARGS__);                                           \
            std::printf("\n");                                                  \
        }                                                                       \
    } while (0)

// Double-precision scalar reference.
static double reference_l2(const float* a, const float* b, std::size_t n) {
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double d = static_cast<double>(a[i]) - static_cast<double>(b[i]);
        s += d * d;
    }
    return s;
}

static bool close_rel(double got, double ref, double eps = 1e-5) {
    if (ref == 0.0) return got == 0.0;
    return std::fabs(got - ref) / std::fabs(ref) <= eps;
}

static std::mt19937 rng(12345);
static void fill(float* p, std::size_t n) {
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (std::size_t i = 0; i < n; ++i) p[i] = dist(rng);
}

static void test_known_value() {
    vdb::AlignedBuffer a(4), b(4);
    const float av[] = {1, 2, 3, 4}, bv[] = {5, 6, 7, 8};
    for (int i = 0; i < 4; ++i) { a[i] = av[i]; b[i] = bv[i]; }
    CHECK(vdb::DistanceEngine::squared_l2(a.data(), b.data(), 4) == 64.0f, "expected 64");
}

static void test_zero_and_identity() {
    for (std::size_t dim : {1u, 7u, 32u, 33u, 128u, 1536u}) {
        vdb::AlignedBuffer a(dim), b(dim);
        fill(a.data(), dim);
        for (std::size_t i = 0; i < dim; ++i) b[i] = a[i];
        CHECK(vdb::DistanceEngine::squared_l2(a.data(), b.data(), dim) == 0.0f, "dim=%zu", dim);
    }
    vdb::AlignedBuffer a(8), b(8);
    CHECK(vdb::DistanceEngine::squared_l2(a.data(), b.data(), 0) == 0.0f, "dim=0");
}

// Every dimension 1..300 exercises main loop + remainder. Exact-size buffers:
// ASan will flag any out-of-bounds read.
static void test_all_dims_vs_reference() {
    for (std::size_t dim = 1; dim <= 300; ++dim) {
        vdb::AlignedBuffer a(dim), b(dim);
        fill(a.data(), dim);
        fill(b.data(), dim);
        const double ref = reference_l2(a.data(), b.data(), dim);
        const float got = vdb::DistanceEngine::squared_l2(a.data(), b.data(), dim);
        CHECK(close_rel(got, ref), "dim=%zu got=%.9g ref=%.9g", dim, (double)got, ref);
    }
}

static void test_standard_dims_many_trials() {
    for (std::size_t dim : {128u, 768u, 1536u, 1000u, 4096u}) {
        vdb::AlignedBuffer a(dim), b(dim);
        for (int t = 0; t < 200; ++t) {
            fill(a.data(), dim);
            fill(b.data(), dim);
            const double ref = reference_l2(a.data(), b.data(), dim);
            const float got = vdb::DistanceEngine::squared_l2(a.data(), b.data(), dim);
            CHECK(close_rel(got, ref), "dim=%zu trial=%d got=%.9g ref=%.9g", dim, t, (double)got, ref);
        }
    }
}

static void test_unaligned_fallback() {
    for (std::size_t dim : {1u, 31u, 33u, 768u}) {
        vdb::AlignedBuffer a(dim + 1), b(dim + 1);   // +1 so pointers below are misaligned
        fill(a.data(), dim + 1);
        fill(b.data(), dim + 1);
        const float* pa = a.data() + 1;
        const float* pb = b.data() + 1;
        CHECK(!vdb::DistanceEngine::is_aligned(pa), "pa should be misaligned");
        const double ref = reference_l2(pa, pb, dim);
        const float got = vdb::DistanceEngine::squared_l2_unaligned(pa, pb, dim);
        CHECK(close_rel(got, ref), "dim=%zu", dim);
    }
}

static void test_properties() {
    const std::size_t dim = 333;
    vdb::AlignedBuffer a(dim), b(dim);
    fill(a.data(), dim);
    fill(b.data(), dim);
    const float ab = vdb::DistanceEngine::squared_l2(a.data(), b.data(), dim);
    const float ba = vdb::DistanceEngine::squared_l2(b.data(), a.data(), dim);
    CHECK(ab >= 0.0f, "non-negative");
    CHECK(close_rel(ab, ba, 1e-6), "symmetry");
}

static void test_padded_dim() {
    using vdb::DistanceEngine;
    CHECK(DistanceEngine::padded_dim(1) == 8, "1");
    CHECK(DistanceEngine::padded_dim(8) == 8, "8");
    CHECK(DistanceEngine::padded_dim(9) == 16, "9");
    CHECK(DistanceEngine::padded_dim(768) == 768, "768");
}

int main() {
    test_known_value();
    test_zero_and_identity();
    test_all_dims_vs_reference();
    test_standard_dims_many_trials();
    test_unaligned_fallback();
    test_properties();
    test_padded_dim();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
