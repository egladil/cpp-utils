#include <benchmark/benchmark.h>

#include <random>
#include <string>
#include <string_view>

#include <null_terminated_string.h>

#include "random_text.h"

namespace {
constexpr size_t ShortLength = 32;
constexpr size_t LongLength = 1024;

void alreadyTerminated(benchmark::State& state) {
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, state.range(0));
    std::string_view view = text;

    for (auto _ : state) {
        benchmark::DoNotOptimize(view);
        const str::NullTerminatedString string(view);
        const char* result = string.c_str();
        benchmark::DoNotOptimize(result);
    }

    state.SetItemsProcessed(state.iterations());
}

void copied(benchmark::State& state) {
    const size_t length = state.range(0);
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, length + 1);
    std::string_view view = std::string_view(text).substr(0, length);

    for (auto _ : state) {
        benchmark::DoNotOptimize(view);
        const str::NullTerminatedString string(view);
        const char* result = string.c_str();
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }

    state.SetBytesProcessed(state.iterations() * length);
}

void copiedStdString(benchmark::State& state) {
    const size_t length = state.range(0);
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, length + 1);
    std::string_view view = std::string_view(text).substr(0, length);

    for (auto _ : state) {
        benchmark::DoNotOptimize(view);
        const std::string string(view);
        const char* result = string.c_str();
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }

    state.SetBytesProcessed(state.iterations() * length);
}

BENCHMARK(alreadyTerminated)->Arg(ShortLength)->Arg(LongLength);
BENCHMARK(copied)->Arg(ShortLength)->Arg(LongLength);
BENCHMARK(copiedStdString)->Arg(ShortLength)->Arg(LongLength);
} // namespace
