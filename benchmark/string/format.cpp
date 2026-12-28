#include <benchmark/benchmark.h>

#include <iterator>
#include <random>
#include <stdio.h>
#include <string>
#include <vector>

#include <format_util.h>

#include "random_text.h"

namespace {
constexpr size_t ValueCount = 1024;

constexpr size_t ShortText = 32;
constexpr size_t LongText = 1024;

struct Values {
    int number;
    double fraction;
};

std::vector<Values> randomValues(std::mt19937& random) {
    std::vector<Values> values(ValueCount);
    for (auto& value : values) {
        value.number = static_cast<int>(100000 + random() % 900000);
        value.fraction = 1000.0 + random() % 8999 + (random() % 1000) / 1000.0;
    }

    return values;
}

template <typename Format> void runFormat(benchmark::State& state, Format format) {
    std::mt19937 random(RandomSeed);
    const std::string text = randomText(random, state.range(0));
    const std::vector<Values> values = randomValues(random);
    const Values* const data = values.data();
    const char* argument = text.c_str();

    size_t index = 0;
    size_t length = 0;
    for (auto _ : state) {
        const Values value = data[index];
        index = (index + 1) & (ValueCount - 1);

        benchmark::DoNotOptimize(argument);
        length = format(argument, value);
    }

    state.SetBytesProcessed(state.iterations() * length);
}

void formatPrintF(benchmark::State& state) {
    runFormat(state, [](const char* text, const Values& value) {
        auto buffer = str::formatPrintF("%s %d %.3f", text, value.number, value.fraction);
        benchmark::DoNotOptimize(buffer.data());
        benchmark::ClobberMemory();
        return buffer.size();
    });
}

void formatSnprintf(benchmark::State& state) {
    runFormat(state, [](const char* text, const Values& value) {
        char buffer[LongText * 2];
        const int length = snprintf(buffer, sizeof(buffer), "%s %d %.3f", text, value.number, value.fraction);
        benchmark::DoNotOptimize(&buffer[0]);
        benchmark::ClobberMemory();
        return static_cast<size_t>(length);
    });
}

void formatFmt(benchmark::State& state) {
    runFormat(state, [](const char* text, const Values& value) {
        fmt::memory_buffer buffer;
        fmt::format_to(std::back_inserter(buffer), "{} {} {:.3f}", text, value.number, value.fraction);
        benchmark::DoNotOptimize(buffer.data());
        benchmark::ClobberMemory();
        return buffer.size();
    });
}

BENCHMARK(formatPrintF)->Arg(ShortText)->Arg(LongText);
BENCHMARK(formatSnprintf)->Arg(ShortText)->Arg(LongText);
BENCHMARK(formatFmt)->Arg(ShortText)->Arg(LongText);
} // namespace
