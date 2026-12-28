#include <benchmark/benchmark.h>

#include <array>
#include <random>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <inline_string.h>
#include <string_util.h>

#include "random_text.h"

namespace {
constexpr size_t PartLength = 16;

template <size_t Length> void constructInlineString(benchmark::State& state) {
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, Length);
    std::string_view view = text;

    for (auto _ : state) {
        benchmark::DoNotOptimize(view);
        str::InlineString<Length + 1> result(view);
        benchmark::DoNotOptimize(result);
    }

    state.SetBytesProcessed(state.iterations() * Length);
}

template <size_t Length> void constructStdString(benchmark::State& state) {
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, Length);
    std::string_view view = text;

    for (auto _ : state) {
        benchmark::DoNotOptimize(view);
        std::string result(view);
        benchmark::DoNotOptimize(result);
    }

    state.SetBytesProcessed(state.iterations() * Length);
}

template <typename TString, size_t Count> std::array<TString, Count> randomParts() {
    std::mt19937 random(RandomSeed);

    return [&]<size_t... I>(std::index_sequence<I...>) {
        return std::array<TString, Count>{((void)I, TString(std::string_view(randomText(random, PartLength))))...};
    }(std::make_index_sequence<Count>());
}

template <typename TString, size_t Count> void concatenate(benchmark::State& state) {
    std::array<TString, Count> parts = randomParts<TString, Count>();

    for (auto _ : state) {
        benchmark::DoNotOptimize(parts);
        auto result = [&]<size_t... I>(std::index_sequence<I...>) {
            if constexpr (std::is_same_v<TString, std::string>) {
                return (... + parts[I]);
            } else {
                return str::concatenate(parts[I]...);
            }
        }(std::make_index_sequence<Count>());
        benchmark::DoNotOptimize(result);
    }

    state.SetBytesProcessed(state.iterations() * Count * PartLength);
}

template <typename TString, size_t Length> void addStdString(benchmark::State& state) {
    std::mt19937 random(RandomSeed);
    TString lhs{std::string_view(randomText(random, Length))};
    std::string rhs = randomText(random, Length);

    for (auto _ : state) {
        benchmark::DoNotOptimize(lhs);
        benchmark::DoNotOptimize(rhs);
        std::string result = lhs + rhs;
        benchmark::DoNotOptimize(result);
    }

    state.SetBytesProcessed(state.iterations() * Length * 2);
}

BENCHMARK(constructInlineString<8>);
BENCHMARK(constructInlineString<32>);
BENCHMARK(constructInlineString<128>);
BENCHMARK(constructInlineString<512>);
BENCHMARK(constructStdString<8>);
BENCHMARK(constructStdString<32>);
BENCHMARK(constructStdString<128>);
BENCHMARK(constructStdString<512>);

BENCHMARK(concatenate<str::InlineString<PartLength + 1>, 2>);
BENCHMARK(concatenate<str::InlineString<PartLength + 1>, 4>);
BENCHMARK(concatenate<str::InlineString<PartLength + 1>, 8>);
BENCHMARK(concatenate<std::string, 2>);
BENCHMARK(concatenate<std::string, 4>);
BENCHMARK(concatenate<std::string, 8>);

BENCHMARK(addStdString<str::InlineString<9>, 8>);
BENCHMARK(addStdString<str::InlineString<129>, 128>);
BENCHMARK(addStdString<std::string, 8>);
BENCHMARK(addStdString<std::string, 128>);
} // namespace
