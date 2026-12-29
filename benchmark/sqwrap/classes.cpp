#include <benchmark/benchmark.h>

#include <stdint.h>
#include <string>

#include <sqwrap.h>

#include "script.h"

namespace {
struct Counter {
    using SqwrapClass = void;

    static inline int64_t constructed = 0;
    static inline int64_t destroyed = 0;

    int64_t value = 0;

    explicit Counter(int64_t value) : value(value) { ++constructed; }
    Counter(const Counter& other) : value(other.value) { ++constructed; }
    ~Counter() { ++destroyed; }

    int64_t plus(int64_t x) const { return value + x; }
};

void construct(Counter* self, int64_t value) {
    new (self) Counter(value);
}

bool registerCounter(Script& script) {
    auto clazz = script.vm->getOrCreateClass<Counter>("Counter");

    return clazz.has_value() && clazz->registerConstructor(&construct) &&
           clazz->registerMemberFunction("plus", &Counter::plus) &&
           script.vm->getRootTable().registerFunction("plus", [](const Counter& c, int64_t x) { return c.value + x; });
}

void constructAndDestroy(benchmark::State& state) {
    Script script;
    if (!registerCounter(script) || !script.run("function run(n) { local total = 0; for (local i = 0; i < n; i++) "
                                                "{ local c = Counter(i); total += 1; } return total; }")) {
        state.SkipWithError("Setup failed");
        return;
    }

    const int64_t constructed = Counter::constructed;
    const int64_t destroyed = Counter::destroyed;

    runCalls(state, script, CallCount);

    const int64_t expected = static_cast<int64_t>(state.iterations()) * CallCount;
    if (Counter::constructed - constructed != expected || Counter::destroyed - destroyed != expected) {
        state.SkipWithError("The instances were not constructed and destroyed");
    }
}

void useInstance(benchmark::State& state, const std::string& expression) {
    Script script;
    if (!registerCounter(script) ||
        !script.run("function run(n) { local c = Counter(1); local total = 0; for (local i = 0; i < n; i++) total += " +
                    expression + "; return total; }")) {
        state.SkipWithError("Setup failed");
        return;
    }

    const int64_t constructed = Counter::constructed;

    runCalls(state, script, IndexSum + CallCount);

    if (Counter::constructed - constructed != static_cast<int64_t>(state.iterations())) {
        state.SkipWithError("The instance was copied");
    }
}

void memberFunction(benchmark::State& state) {
    useInstance(state, "c.plus(i)");
}

void passInstance(benchmark::State& state) {
    useInstance(state, "plus(c, i)");
}

BENCHMARK(constructAndDestroy);
BENCHMARK(memberFunction);
BENCHMARK(passInstance);
} // namespace
