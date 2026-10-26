#include <benchmark/benchmark.h>
#include "skiplist.hh"
#include <vector>
#include <random>
#include <algorithm>

// ----------------------------------------------------------------------------
// 6 geometrically spaced sizes (2^10 to 2^20) * 3 independent height seeds
// ----------------------------------------------------------------------------
static void BenchmarkArguments(benchmark::Benchmark* b) {
    const std::vector<int> sizes = {1 << 10, 1 << 12, 1 << 14, 1 << 16, 1 << 18, 1 << 20};
    const std::vector<int> seeds = {101, 202, 303};
    for (int size : sizes) {
        for (int seed : seeds) {
            b->Args({size, seed}); // arg(0) = N, arg(1) = seed
        }
    }
}

// ----------------------------------------------------------------------------
// Kernel 1: Search
// 50% hits and 50% misses spread across the key range. Pre-generate queries.
// ----------------------------------------------------------------------------
static void BM_Search(benchmark::State& state) {
    int N = state.range(0);
    int seed = state.range(1);

    SkipList S(seed, 32);
    // Insert even numbers: 0, 2, 4, ..., 2N-2
    for (int i = 0; i < N; ++i) {
        S.insert(i * 2);
    }

    // Pre-generate queries: half hits (even), half misses (odd)
    std::mt19937_64 rng(seed ^ 0x9999);
    std::uniform_int_distribution<KeyType> dist(0, 2 * N - 1);
    const int num_queries = 1000;
    std::vector<KeyType> queries(num_queries);
    for (int i = 0; i < num_queries; i++) {
        // Simple trick to guarantee 50% hit/miss ratio:
        KeyType val = dist(rng);
        if (i % 2 == 0) queries[i] = val & ~1LL; // force even (hit)
        else            queries[i] = val | 1LL;  // force odd (miss)
    }

    // Estimate the speed
    for (auto _ : state) {
        for (KeyType q : queries) {
            benchmark::DoNotOptimize(S.search(q));
        }
    }
    
    state.SetComplexityN(N);
    state.SetItemsProcessed(state.iterations() * num_queries);
}
BENCHMARK(BM_Search)->Apply(BenchmarkArguments)->Complexity(benchmark::oLogN);

// ----------------------------------------------------------------------------
// Kernel 2: Insert
// N keys before insertion. Use fixed-size batches of strictly absent keys.
// Restore state via untimed private erase helper.
// ----------------------------------------------------------------------------
static void BM_Insert(benchmark::State& state) {
    int N = state.range(0);
    int seed = state.range(1);

    SkipList S(seed, 32);
    for (int i = 0; i < N; ++i) {
        S.insert(i * 2); // Insert even numbers
    }

    // Fixed-size batch of absent keys (odd numbers)
    const int batch_size = 100;
    std::vector<KeyType> absent_keys(batch_size);
    for (int i = 0; i < batch_size; ++i) {
        absent_keys[i] = (i * 2) + 1; 
    }

    for (auto _ : state) {
        // Timed region: insert the batch
        for (KeyType k : absent_keys) {
            benchmark::DoNotOptimize(S.insert(k));
        }

        state.PauseTiming();
        // Untimed restoration: erase the newly inserted keys
        for (KeyType k : absent_keys) {
            S.erase_for_restore(k);
        }
        state.ResumeTiming();
    }
    
    state.SetComplexityN(N);
    state.SetItemsProcessed(state.iterations() * batch_size);
}
BENCHMARK(BM_Insert)->Apply(BenchmarkArguments)->Complexity(benchmark::oLogN);

// ----------------------------------------------------------------------------
// Kernel 3: Split (Structural Implementation)
// N keys before operation. Pivot gives approx equal sizes.
// Restore state by reversing the operation using ordered_union.
// ----------------------------------------------------------------------------
static void BM_Split_Structural(benchmark::State& state) {
    int N = state.range(0);
    int seed = state.range(1);

    SkipList S(seed, 32);
    for (int i = 0; i < N; ++i) {
        S.insert(i);
    }
    KeyType pivot = N / 2; // Median pivot

    for (auto _ : state) {
        auto [L, R] = S.split(pivot);

        state.PauseTiming();
        // Untimed restoration: instant O(log N) union
        S = SkipList::ordered_union(L, R);
        state.ResumeTiming();
    }
    
    state.SetComplexityN(N);
}
BENCHMARK(BM_Split_Structural)->Apply(BenchmarkArguments)->Complexity(benchmark::oLogN);

// ----------------------------------------------------------------------------
// Kernel 3 Baseline: Split Rebuilding Implementation
// ----------------------------------------------------------------------------
static void BM_Split_Rebuilding(benchmark::State& state) {
    int N = state.range(0);
    int seed = state.range(1);

    SkipList S(seed, 32);
    for (int i = 0; i < N; ++i) {
        S.insert(i);
    }
    KeyType pivot = N / 2;

    for (auto _ : state) {
        auto [L, R] = S.split_rebuilding(pivot);

        state.PauseTiming();
        // Untimed restoration: structural union is safe here because 
        // split_rebuilding outputs valid independent nodes.
        S = SkipList::ordered_union(L, R);
        state.ResumeTiming();
    }
    
    state.SetComplexityN(N);
}
// Expecting O(N log N) or O(N) depending on insertion logic, but we fit against N
BENCHMARK(BM_Split_Rebuilding)->Apply(BenchmarkArguments)->Complexity(benchmark::oAuto);

// ----------------------------------------------------------------------------
// Kernel 4: Ordered Union
// N = |A| + |B|. Disjoint ordered ranges, |A| = |B| = N/2.
// Restore state by reversing the operation using split.
// ----------------------------------------------------------------------------
static void BM_OrderedUnion(benchmark::State& state) {
    int N = state.range(0);
    int seed = state.range(1);
    
    int half_N = N / 2;
    std::mt19937_64 rng(seed);
    
    SkipList A(rng(), 32);
    SkipList B(rng(), 32);
    
    // A: 0, 1, 2 ... half_N - 1
    for (int i = 0; i < half_N; ++i) A.insert(i);
    // B: half_N, half_N+1 ... N - 1
    for (int i = half_N; i < N; ++i) B.insert(i);
    
    KeyType pivot = half_N - 1; // Exactly between A and B

    for (auto _ : state) {
        SkipList U = SkipList::ordered_union(A, B);

        state.PauseTiming();
        // Untimed restoration: instant O(log N) split
        auto [L, R] = U.split(pivot);
        A = std::move(L);
        B = std::move(R);
        state.ResumeTiming();
    }
    
    state.SetComplexityN(N);
}
BENCHMARK(BM_OrderedUnion)->Apply(BenchmarkArguments)->Complexity(benchmark::oLogN);

BENCHMARK_MAIN();