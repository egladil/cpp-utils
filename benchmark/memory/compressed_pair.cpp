#include <benchmark/benchmark.h>

#include <random>
#include <stdint.h>
#include <utility>
#include <vector>

#include <compressed_pair.h>

namespace {
constexpr uint32_t RandomSeed = 0x5eed;
constexpr size_t PairCount = 1024;

struct Empty {
    bool operator==(const Empty&) const = default;
};

using Compressed = memory::CompressedPair<uint64_t, Empty>;
using Standard = std::pair<uint64_t, Empty>;

uint64_t first(const Compressed& pair) {
    return pair.first();
}

uint64_t first(const Standard& pair) {
    return pair.first;
}

template <typename TPair> std::vector<TPair> randomPairs(size_t count, uint32_t seed, uint32_t limit = UINT32_MAX) {
    std::mt19937 random(seed);

    std::vector<TPair> pairs;
    pairs.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        const uint64_t value = random() % limit;
        pairs.emplace_back(value, Empty{});
    }

    return pairs;
}

template <typename TPair> void scan(benchmark::State& state) {
    const size_t count = state.range(0);
    const std::vector<TPair> pairs = randomPairs<TPair>(count, RandomSeed);

    for (auto _ : state) {
        benchmark::DoNotOptimize(pairs.data());

        uint64_t sum = 0;
        for (const auto& pair : pairs) {
            sum += first(pair);
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * count);
}

template <typename TPair> void copy(benchmark::State& state) {
    const std::vector<TPair> source = randomPairs<TPair>(PairCount, RandomSeed);
    std::vector<TPair> destination = randomPairs<TPair>(PairCount, RandomSeed + 1);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source.data());

        for (size_t i = 0; i < PairCount; ++i) {
            destination[i] = source[i];
        }
        benchmark::DoNotOptimize(destination.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * PairCount);
}

template <typename TPair> void swap(benchmark::State& state) {
    std::vector<TPair> lhs = randomPairs<TPair>(PairCount, RandomSeed);
    std::vector<TPair> rhs = randomPairs<TPair>(PairCount, RandomSeed + 1);

    for (auto _ : state) {
        for (size_t i = 0; i < PairCount; ++i) {
            using std::swap;
            swap(lhs[i], rhs[i]);
        }
        benchmark::DoNotOptimize(lhs.data());
        benchmark::DoNotOptimize(rhs.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * PairCount);
}

template <typename TPair> void compare(benchmark::State& state) {
    const std::vector<TPair> lhs = randomPairs<TPair>(PairCount, RandomSeed, 2);
    const std::vector<TPair> rhs = randomPairs<TPair>(PairCount, RandomSeed + 1, 2);

    for (auto _ : state) {
        benchmark::DoNotOptimize(lhs.data());
        benchmark::DoNotOptimize(rhs.data());

        size_t equal = 0;
        for (size_t i = 0; i < PairCount; ++i) {
            equal += lhs[i] == rhs[i];
        }
        benchmark::DoNotOptimize(equal);
    }

    state.SetItemsProcessed(state.iterations() * PairCount);
}

void scanSizes(benchmark::Benchmark* benchmark) {
    benchmark->Range(1 << 10, 4 << 20);
}

BENCHMARK(scan<Standard>)->Apply(scanSizes);
BENCHMARK(scan<Compressed>)->Apply(scanSizes);
BENCHMARK(copy<Standard>);
BENCHMARK(copy<Compressed>);
BENCHMARK(swap<Standard>);
BENCHMARK(swap<Compressed>);
BENCHMARK(compare<Standard>);
BENCHMARK(compare<Compressed>);
} // namespace
