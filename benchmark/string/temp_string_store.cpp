#include <benchmark/benchmark.h>

#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <temp_string_store.h>

#include "random_text.h"

namespace {
/** @brief Number of strings stored in each iteration. */
constexpr size_t StringCount = 64;

/**
 * @brief Creates StringCount random strings, the same ones on every call.
 * @param length Length of each string
 * @return the strings
 */
std::vector<std::string> randomStrings(size_t length) {
    std::mt19937 random(RandomSeed);
    std::vector<std::string> strings;
    for (size_t i = 0; i < StringCount; ++i) {
        strings.push_back(randomText(random, length));
    }

    return strings;
}

/**
 * @brief Measures storing strings in a TempStringStore and clearing it.
 * @param state The benchmark state; its range is the string length
 */
void tempStringStore(benchmark::State& state) {
    const std::vector<std::string> strings = randomStrings(state.range(0));
    str::TempStringStore<> store;

    for (auto _ : state) {
        for (const std::string& string : strings) {
            benchmark::DoNotOptimize(store.store(std::string_view(string)));
        }
        benchmark::ClobberMemory();
        store.clear();
    }

    state.SetItemsProcessed(state.iterations() * StringCount);
}

/**
 * @brief Measures the baseline of copying strings into a vector and clearing it.
 * @param state The benchmark state; its range is the string length
 */
void stdStringVector(benchmark::State& state) {
    const std::vector<std::string> strings = randomStrings(state.range(0));
    std::vector<std::string> store;

    for (auto _ : state) {
        for (const std::string& string : strings) {
            benchmark::DoNotOptimize(store.emplace_back(string).c_str());
        }
        benchmark::ClobberMemory();
        store.clear();
    }

    state.SetItemsProcessed(state.iterations() * StringCount);
}

BENCHMARK(tempStringStore)->Arg(8)->Arg(64)->Arg(2048);
BENCHMARK(stdStringVector)->Arg(8)->Arg(64)->Arg(2048);
} // namespace
