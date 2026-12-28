#include <benchmark/benchmark.h>

#include <algorithm>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <string_util.h>

#include "random_text.h"

namespace {
constexpr size_t InputCount = 1024;

constexpr std::string_view IdentifierAlphabet = "aaaabcdeeeefghiiilmnoooprstuvxyzABCDEST0123__--  ";

template <typename TString> std::vector<TString> randomInputs(size_t length) {
    std::mt19937 random(RandomSeed);

    std::vector<TString> inputs;
    inputs.reserve(InputCount);
    for (size_t i = 0; i < InputCount; ++i) {
        const std::string text = randomText(random, length, IdentifierAlphabet);
        inputs.emplace_back(std::string_view(text));
    }

    return inputs;
}

template <typename TString, typename Op> void runInputs(benchmark::State& state, size_t length, Op op) {
    const std::vector<TString> inputs = randomInputs<TString>(length);
    const TString* const data = inputs.data();

    size_t index = 0;
    for (auto _ : state) {
        const TString* input = &data[index];
        index = (index + 1) & (InputCount - 1);

        benchmark::DoNotOptimize(input);
        auto result = op(*input);
        benchmark::DoNotOptimize(result);
    }

    state.SetBytesProcessed(state.iterations() * length);
}

constexpr auto ToUpper = [](char character) {
    return character >= 'a' && character <= 'z' ? static_cast<char>(character - 'a' + 'A') : character;
};

template <size_t Length> void replace(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length,
                                             [](const auto& input) { return str::replace(input, 'a', '_'); });
}

template <size_t Length> void replaceStdString(benchmark::State& state) {
    runInputs<std::string>(state, Length, [](const std::string& input) {
        std::string result = input;
        std::replace(result.begin(), result.end(), 'a', '_');
        return result;
    });
}

template <size_t Length> void transform(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length,
                                             [](const auto& input) { return str::transform(input, ToUpper); });
}

template <size_t Length> void transformStdString(benchmark::State& state) {
    runInputs<std::string>(state, Length, [](const std::string& input) {
        std::string result(input.size(), '\0');
        std::transform(input.begin(), input.end(), result.begin(), ToUpper);
        return result;
    });
}

template <size_t Length> void toUpperSnakeCase(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length,
                                             [](const auto& input) { return str::toUpperSnakeCase(input); });
}

template <size_t Length> void toLowerSnakeCase(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length,
                                             [](const auto& input) { return str::toLowerSnakeCase(input); });
}

template <size_t Length> void toPascalCase(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length, [](const auto& input) { return str::toPascalCase(input); });
}

template <size_t Length> void toCamelCase(benchmark::State& state) {
    runInputs<str::InlineString<Length + 1>>(state, Length, [](const auto& input) { return str::toCamelCase(input); });
}

BENCHMARK(replace<32>);
BENCHMARK(replace<512>);
BENCHMARK(replaceStdString<32>);
BENCHMARK(replaceStdString<512>);
BENCHMARK(transform<32>);
BENCHMARK(transform<512>);
BENCHMARK(transformStdString<32>);
BENCHMARK(transformStdString<512>);
BENCHMARK(toUpperSnakeCase<32>);
BENCHMARK(toUpperSnakeCase<128>);
BENCHMARK(toLowerSnakeCase<32>);
BENCHMARK(toLowerSnakeCase<128>);
BENCHMARK(toPascalCase<32>);
BENCHMARK(toPascalCase<128>);
BENCHMARK(toCamelCase<32>);
BENCHMARK(toCamelCase<128>);
} // namespace
