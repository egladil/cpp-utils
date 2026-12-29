#include <benchmark/benchmark.h>

#include <random>
#include <stdint.h>
#include <string>
#include <utility>
#include <vector>

#include <sqwrap.h>

#include "script.h"

namespace {
constexpr uint32_t RandomSeed = 0x5eed;
constexpr size_t ValueCount = 1024;

void createAndDestroy(benchmark::State& state) {
    for (auto _ : state) {
        auto vm = sqwrap::Vm::create();
        benchmark::DoNotOptimize(vm);
    }

    Script script;
    if (!script.run("x <- 1;")) {
        state.SkipWithError("A new VM cannot run scripts");
    }

    state.SetItemsProcessed(state.iterations());
}

void execute(benchmark::State& state, const std::string& source, int64_t expected) {
    Script script;
    if (!script.run("runs <- 0; result <- 0;")) {
        state.SkipWithError("Setup failed");
        return;
    }

    fmt::memory_buffer buf;
    buf.append(source);

    for (auto _ : state) {
        if (!script.vm->execute(buf, "benchmark")) {
            state.SkipWithError("The script failed");
            break;
        }
    }

    auto& root = script.vm->getRootTable();
    if (root.get<int64_t>("runs") != static_cast<int64_t>(state.iterations()) ||
        root.get<int64_t>("result") != expected) {
        state.SkipWithError("The script did not do its work");
    }
    script.checkStack(state);

    state.SetBytesProcessed(state.iterations() * source.size());
}

void executeSmall(benchmark::State& state) {
    execute(state, "result = 6 * 7; runs += 1;", 42);
}

void executeLarge(benchmark::State& state) {
    std::string source;
    std::string calls;
    int64_t expected = 0;

    for (int64_t i = 0; i < state.range(0); ++i) {
        const std::string name = "f" + std::to_string(i);
        source += "function " + name + "(a) { local b = a * 2; return b + " + std::to_string(i) + "; }\n";
        calls += "total += " + name + "(1);\n";
        expected += 2 + i;
    }
    source += "local total = 0;\n" + calls + "result = total;\nruns += 1;\n";

    execute(state, source, expected);
}

std::vector<std::pair<int64_t, int64_t>> randomValues() {
    std::mt19937 random(RandomSeed);

    std::vector<std::pair<int64_t, int64_t>> values(ValueCount);
    for (auto& [lhs, rhs] : values) {
        lhs = random() % 1000000;
        rhs = random() % 1000000;
    }

    return values;
}

template <typename Call> void runAdd(benchmark::State& state, Script& script, Call call) {
    const auto values = randomValues();

    size_t index = 0;
    for (auto _ : state) {
        const auto [lhs, rhs] = values[index];
        index = (index + 1) & (ValueCount - 1);

        if (call(lhs, rhs) != lhs + rhs) {
            state.SkipWithError("The call failed or returned the wrong value");
            break;
        }
    }

    script.checkStack(state);
    state.SetItemsProcessed(state.iterations());
}

void tableInvoke(benchmark::State& state) {
    Script script;
    if (!script.run("function add(a, b) { return a + b; }")) {
        state.SkipWithError("Setup failed");
        return;
    }

    auto& root = script.vm->getRootTable();
    runAdd(state, script, [&](int64_t lhs, int64_t rhs) { return root.invoke<int64_t>("add", lhs, rhs); });
}

void closureInvoke(benchmark::State& state) {
    Script script;
    if (!script.run("function add(a, b) { return a + b; }")) {
        state.SkipWithError("Setup failed");
        return;
    }

    const auto add = script.vm->getRootTable().get<sqwrap::Closure>("add");
    if (!add.has_value()) {
        state.SkipWithError("Setup failed");
        return;
    }

    runAdd(state, script, [&](int64_t lhs, int64_t rhs) { return add->invoke<int64_t>(lhs, rhs); });
}

BENCHMARK(createAndDestroy);
BENCHMARK(executeSmall);
BENCHMARK(executeLarge)->Arg(16)->Arg(256);
BENCHMARK(tableInvoke);
BENCHMARK(closureInvoke);
} // namespace
