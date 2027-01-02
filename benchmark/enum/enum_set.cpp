#include <benchmark/benchmark.h>

#include <set>

#include <enum_set.h>

#include "enums.h"

namespace {
/**
 * @brief Measures inserting values into an empty set.
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Set> void setInsert(benchmark::State& state) {
    const std::vector<Value> values = randomValues(state.range(0));

    for (auto _ : state) {
        Set set;
        for (Value value : values) {
            set.insert(value);
        }
        benchmark::DoNotOptimize(set);
    }

    state.SetItemsProcessed(state.iterations() * values.size());
}

/**
 * @brief Measures membership tests against a set filled from half as many draws.
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Set> void setContains(benchmark::State& state) {
    const std::vector<Value> values = randomValues(state.range(0));
    const std::vector<Value> members = randomValues(state.range(0) / 2);
    Set set;
    for (Value value : members) {
        set.insert(value);
    }

    for (auto _ : state) {
        size_t found = 0;
        for (Value value : values) {
            found += set.contains(value);
        }
        benchmark::DoNotOptimize(found);
    }

    state.SetItemsProcessed(state.iterations() * values.size());
}

/**
 * @brief Measures summing the elements of a set.
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Set> void setIterate(benchmark::State& state) {
    Set set;
    for (Value value : randomValues(state.range(0))) {
        set.insert(value);
    }

    for (auto _ : state) {
        benchmark::DoNotOptimize(set);
        int sum = 0;
        for (Value value : set) {
            sum += static_cast<int>(value);
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * set.size());
}

BENCHMARK(setInsert<enums::EnumSet<Value>>)->Arg(16)->Arg(256);
BENCHMARK(setInsert<std::set<Value>>)->Arg(16)->Arg(256);
BENCHMARK(setContains<enums::EnumSet<Value>>)->Arg(16)->Arg(256);
BENCHMARK(setContains<std::set<Value>>)->Arg(16)->Arg(256);
BENCHMARK(setIterate<enums::EnumSet<Value>>)->Arg(16)->Arg(256);
BENCHMARK(setIterate<std::set<Value>>)->Arg(16)->Arg(256);
} // namespace
