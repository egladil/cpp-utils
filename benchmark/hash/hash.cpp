#include <benchmark/benchmark.h>

#include <cstddef>
#include <functional>
#include <random>
#include <span>
#include <stdint.h>
#include <string>
#include <string_view>
#include <vector>

#include <fnv1a.h>
#include <murmur.h>

namespace {
constexpr uint32_t RandomSeed = 0x5eed;

constexpr size_t KeyCount = 1024;
constexpr size_t MixedKeyCount = 16384;

constexpr size_t MinKeyLength = 4;
constexpr size_t MaxKeyLength = 32;

constexpr auto Fnv1a32 = [](const auto& input) { return hash::fnv1a<uint32_t>(input); };
constexpr auto Fnv1a64 = [](const auto& input) { return hash::fnv1a<uint64_t>(input); };

constexpr auto Murmur32 = [](const auto& input) { return hash::murmurHash3<uint32_t>(input.begin(), input.end()); };
constexpr auto Murmur64 = [](const auto& input) { return hash::murmurHash3<uint64_t>(input.begin(), input.end()); };

constexpr auto StdHash = [](const auto& input) {
    const std::string_view view(reinterpret_cast<const char*>(input.data()), input.size());
    return std::hash<std::string_view>{}(view);
};

std::vector<std::byte> randomBytes(size_t size) {
    std::mt19937 random(RandomSeed);

    std::vector<std::byte> bytes(size);
    for (auto& byte : bytes) {
        byte = static_cast<std::byte>(random() & 0xff);
    }

    return bytes;
}

std::string randomKey(std::mt19937& random, size_t length) {
    std::string key(length, '\0');
    for (auto& character : key) {
        character = static_cast<char>('a' + random() % 26);
    }

    return key;
}

std::vector<std::string> randomKeys(size_t length) {
    std::mt19937 random(RandomSeed);

    std::vector<std::string> keys(KeyCount);
    for (auto& key : keys) {
        key = randomKey(random, length);
    }

    return keys;
}

std::vector<std::string> randomMixedKeys() {
    std::mt19937 random(RandomSeed);

    std::vector<std::string> keys(MixedKeyCount);
    for (auto& key : keys) {
        const size_t length = MinKeyLength + random() % (MaxKeyLength - MinKeyLength + 1);
        key = randomKey(random, length);
    }

    return keys;
}

template <auto Hash> void runBytes(benchmark::State& state, size_t size) {
    const std::vector<std::byte> bytes = randomBytes(size);
    std::span<const std::byte> input(bytes);

    for (auto _ : state) {
        benchmark::DoNotOptimize(input);
        benchmark::DoNotOptimize(Hash(input));
    }

    state.SetBytesProcessed(state.iterations() * size);
}

template <auto Hash> void hashBytes(benchmark::State& state) {
    runBytes<Hash>(state, state.range(0));
}

template <auto Hash> void hashTail(benchmark::State& state) {
    constexpr size_t BlockBytes = 64;

    runBytes<Hash>(state, BlockBytes + state.range(0));
}

template <auto Hash> void runKeys(benchmark::State& state, const std::vector<std::string>& keys) {
    const std::string* const data = keys.data();
    const size_t mask = keys.size() - 1;

    size_t totalKeyBytes = 0;
    for (const auto& key : keys) {
        totalKeyBytes += key.size();
    }

    size_t index = 0;
    for (auto _ : state) {
        std::string_view key = data[index];
        index = (index + 1) & mask;

        benchmark::DoNotOptimize(key);
        benchmark::DoNotOptimize(Hash(key));
    }

    state.SetItemsProcessed(state.iterations());
    state.SetBytesProcessed(state.iterations() * totalKeyBytes / keys.size());
}

template <auto Hash> void hashKeys(benchmark::State& state) {
    runKeys<Hash>(state, randomKeys(state.range(0)));
}

template <auto Hash> void hashMixedKeys(benchmark::State& state) {
    runKeys<Hash>(state, randomMixedKeys());
}

void byteSizes(benchmark::Benchmark* benchmark) {
    benchmark->Range(8, 64 << 10);
}

void keyLengths(benchmark::Benchmark* benchmark) {
    benchmark->RangeMultiplier(2)->Range(MinKeyLength, MaxKeyLength);
}

BENCHMARK(hashBytes<Fnv1a32>)->Apply(byteSizes);
BENCHMARK(hashBytes<Fnv1a64>)->Apply(byteSizes);
BENCHMARK(hashBytes<Murmur32>)->Apply(byteSizes);
BENCHMARK(hashBytes<Murmur64>)->Apply(byteSizes);
BENCHMARK(hashBytes<StdHash>)->Apply(byteSizes);

BENCHMARK(hashTail<Murmur32>)->DenseRange(0, sizeof(uint32_t) - 1);
BENCHMARK(hashTail<Murmur64>)->DenseRange(0, sizeof(uint64_t) - 1);

BENCHMARK(hashKeys<Fnv1a32>)->Apply(keyLengths);
BENCHMARK(hashKeys<Fnv1a64>)->Apply(keyLengths);
BENCHMARK(hashKeys<Murmur32>)->Apply(keyLengths);
BENCHMARK(hashKeys<Murmur64>)->Apply(keyLengths);
BENCHMARK(hashKeys<StdHash>)->Apply(keyLengths);

BENCHMARK(hashMixedKeys<Fnv1a32>);
BENCHMARK(hashMixedKeys<Fnv1a64>);
BENCHMARK(hashMixedKeys<Murmur32>);
BENCHMARK(hashMixedKeys<Murmur64>);
BENCHMARK(hashMixedKeys<StdHash>);
} // namespace
