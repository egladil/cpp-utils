#include <benchmark/benchmark.h>

#include <map>

#include <enum_map.h>

#include "enums.h"

namespace {
/**
 * @brief Measures counting keys into an empty map with operator[].
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Map> void mapInsert(benchmark::State& state) {
    const std::vector<Value> keys = randomValues(state.range(0));

    for (auto _ : state) {
        Map map;
        for (Value key : keys) {
            ++map[key];
        }
        benchmark::DoNotOptimize(map);
    }

    state.SetItemsProcessed(state.iterations() * keys.size());
}

/**
 * @brief Measures lookups in a map filled from half as many draws as are looked up.
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Map> void mapFind(benchmark::State& state) {
    const std::vector<Value> keys = randomValues(state.range(0));
    Map map;
    for (Value key : randomValues(state.range(0) / 2)) {
        map[key] = 1;
    }

    for (auto _ : state) {
        int sum = 0;
        for (Value key : keys) {
            const auto it = map.find(key);
            if (it != map.end()) {
                sum += it->second;
            }
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * keys.size());
}

/**
 * @brief Measures summing the values of a map.
 * @param state The benchmark state; its range is the number of values drawn
 */
template <typename Map> void mapIterate(benchmark::State& state) {
    Map map;
    for (Value key : randomValues(state.range(0))) {
        map[key] = 1;
    }

    for (auto _ : state) {
        benchmark::DoNotOptimize(map);
        int sum = 0;
        for (const auto& [key, value] : map) {
            sum += value;
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * map.size());
}

BENCHMARK(mapInsert<enums::EnumMap<Value, int>>)->Arg(16)->Arg(256);
BENCHMARK(mapInsert<std::map<Value, int>>)->Arg(16)->Arg(256);
BENCHMARK(mapFind<enums::EnumMap<Value, int>>)->Arg(16)->Arg(256);
BENCHMARK(mapFind<std::map<Value, int>>)->Arg(16)->Arg(256);
BENCHMARK(mapIterate<enums::EnumMap<Value, int>>)->Arg(16)->Arg(256);
BENCHMARK(mapIterate<std::map<Value, int>>)->Arg(16)->Arg(256);
} // namespace
