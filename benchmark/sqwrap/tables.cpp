#include <benchmark/benchmark.h>

#include <algorithm>
#include <numeric>
#include <random>
#include <stdint.h>
#include <string>
#include <vector>

#include <sqwrap.h>

#include "script.h"

namespace {
constexpr uint32_t RandomSeed = 0x5eed;
constexpr size_t KeyCount = 1024;

std::vector<std::string> makeKeys(const std::string& prefix) {
    std::vector<std::string> keys;
    keys.reserve(KeyCount);
    for (size_t i = 0; i < KeyCount; ++i) {
        keys.push_back(prefix + std::to_string(i));
    }

    std::mt19937 random(RandomSeed);
    std::shuffle(keys.begin(), keys.end(), random);

    return keys;
}

sqwrap::Table makeTable(Script& script, const std::vector<std::string>& keys) {
    sqwrap::Table table = script.vm->newTable();
    for (size_t i = 0; i < keys.size(); ++i) {
        table.set(keys[i], static_cast<int64_t>(i));
    }

    return table;
}

void rawSet(HSQUIRRELVM vm, const HSQOBJECT& table, const std::string& key, int64_t value) {
    sq_pushobject(vm, table);
    sq_pushstring(vm, key.data(), key.size());
    sq_pushinteger(vm, value);
    sq_newslot(vm, -3, SQFalse);
    sq_pop(vm, 1);
}

std::optional<int64_t> rawGet(HSQUIRRELVM vm, const HSQOBJECT& table, const std::string& key) {
    sq_pushobject(vm, table);
    sq_pushstring(vm, key.data(), key.size());
    if (SQ_FAILED(sq_get(vm, -2))) {
        sq_pop(vm, 1);
        return {};
    }

    SQInteger value = 0;
    const bool isInteger = SQ_SUCCEEDED(sq_getinteger(vm, -1, &value));
    sq_pop(vm, 2);

    return isInteger ? std::optional<int64_t>(value) : std::nullopt;
}

template <typename Set> void runTableSet(benchmark::State& state, Set set) {
    Script script;
    const std::vector<std::string> keys = makeKeys("key");
    sqwrap::Table table = makeTable(script, keys);

    size_t index = 0;
    int64_t value = 0;
    for (auto _ : state) {
        set(table, keys[index], ++value);
        index = (index + 1) & (KeyCount - 1);
    }

    const size_t last = (index + KeyCount - 1) & (KeyCount - 1);
    if (table.get<int64_t>(keys[last]) != value || table.size() != static_cast<int64_t>(KeyCount)) {
        state.SkipWithError("The values were not set");
    }
    script.checkStack(state);

    state.SetItemsProcessed(state.iterations());
}

void tableSet(benchmark::State& state) {
    runTableSet(state,
                [](sqwrap::Table& table, const std::string& key, int64_t value) { table.set(key, std::move(value)); });
}

void rawTableSet(benchmark::State& state) {
    runTableSet(state, [](sqwrap::Table& table, const std::string& key, int64_t value) {
        rawSet(sqwrap::ScopedVm::get(), table.handle(), key, value);
    });
}

template <typename Get> void runTableGet(benchmark::State& state, bool hit, Get get) {
    Script script;
    const std::vector<std::string> keys = makeKeys("key");
    const std::vector<std::string> otherKeys = makeKeys("other");
    sqwrap::Table table = makeTable(script, keys);
    const sqwrap::Table other = makeTable(script, otherKeys);
    const std::vector<std::string>& lookups = hit ? keys : otherKeys;

    size_t index = 0;
    for (auto _ : state) {
        const std::optional<int64_t> value = get(table, lookups[index]);
        const std::optional<int64_t> expected = hit ? std::optional<int64_t>(index) : std::nullopt;
        if (value != expected) {
            state.SkipWithError("The wrong value was returned");
            break;
        }
        index = (index + 1) & (KeyCount - 1);
    }

    script.checkStack(state);
    state.SetItemsProcessed(state.iterations());
}

std::optional<int64_t> wrappedGet(sqwrap::Table& table, const std::string& key) {
    return table.get<int64_t>(key);
}

std::optional<int64_t> plainGet(sqwrap::Table& table, const std::string& key) {
    return rawGet(sqwrap::ScopedVm::get(), table.handle(), key);
}

void tableGetHit(benchmark::State& state) {
    runTableGet(state, true, wrappedGet);
}

void rawTableGetHit(benchmark::State& state) {
    runTableGet(state, true, plainGet);
}

void tableGetMiss(benchmark::State& state) {
    runTableGet(state, false, wrappedGet);
}

void rawTableGetMiss(benchmark::State& state) {
    runTableGet(state, false, plainGet);
}

std::vector<int64_t> randomIndices() {
    std::vector<int64_t> indices(KeyCount);
    std::iota(indices.begin(), indices.end(), 0);

    std::mt19937 random(RandomSeed);
    std::shuffle(indices.begin(), indices.end(), random);

    return indices;
}

template <typename Set> void runArraySet(benchmark::State& state, Set set) {
    Script script;
    sqwrap::Array array = script.vm->newArray(KeyCount);
    const std::vector<int64_t> indices = randomIndices();

    size_t index = 0;
    int64_t value = 0;
    for (auto _ : state) {
        set(array, indices[index], ++value);
        index = (index + 1) & (KeyCount - 1);
    }

    const size_t last = (index + KeyCount - 1) & (KeyCount - 1);
    if (array.get<int64_t>(int64_t(indices[last])) != value || array.size() != static_cast<int64_t>(KeyCount)) {
        state.SkipWithError("The values were not set");
    }
    script.checkStack(state);

    state.SetItemsProcessed(state.iterations());
}

void arraySet(benchmark::State& state) {
    runArraySet(state, [](sqwrap::Array& array, int64_t index, int64_t value) { array.set(index, std::move(value)); });
}

void rawArraySet(benchmark::State& state) {
    runArraySet(state, [](sqwrap::Array& array, int64_t index, int64_t value) {
        HSQUIRRELVM vm = sqwrap::ScopedVm::get();
        sq_pushobject(vm, array.handle());
        sq_pushinteger(vm, index);
        sq_pushinteger(vm, value);
        sq_set(vm, -3);
        sq_pop(vm, 1);
    });
}

template <typename Get> void runArrayGet(benchmark::State& state, Get get) {
    Script script;
    sqwrap::Array array = script.vm->newArray(KeyCount);
    for (size_t i = 0; i < KeyCount; ++i) {
        array.set(static_cast<int64_t>(i), static_cast<int64_t>(i));
    }
    const std::vector<int64_t> indices = randomIndices();

    size_t index = 0;
    for (auto _ : state) {
        const int64_t element = indices[index];
        index = (index + 1) & (KeyCount - 1);

        if (get(array, element) != element) {
            state.SkipWithError("The wrong value was returned");
            break;
        }
    }

    script.checkStack(state);
    state.SetItemsProcessed(state.iterations());
}

void arrayGet(benchmark::State& state) {
    runArrayGet(state, [](sqwrap::Array& array, int64_t index) { return array.get<int64_t>(index); });
}

void rawArrayGet(benchmark::State& state) {
    runArrayGet(state, [](sqwrap::Array& array, int64_t index) -> std::optional<int64_t> {
        HSQUIRRELVM vm = sqwrap::ScopedVm::get();
        sq_pushobject(vm, array.handle());
        sq_pushinteger(vm, index);
        if (SQ_FAILED(sq_get(vm, -2))) {
            sq_pop(vm, 1);
            return {};
        }

        SQInteger value = 0;
        const bool isInteger = SQ_SUCCEEDED(sq_getinteger(vm, -1, &value));
        sq_pop(vm, 2);

        return isInteger ? std::optional<int64_t>(value) : std::nullopt;
    });
}

template <typename Sum> void runIterate(benchmark::State& state, Sum sum) {
    const int64_t count = state.range(0);

    Script script;
    sqwrap::Table table = script.vm->newTable();
    for (int64_t i = 0; i < count; ++i) {
        table.set(int64_t(i), int64_t(i));
    }

    for (auto _ : state) {
        if (sum(table) != count * (count - 1) / 2) {
            state.SkipWithError("Not every value was visited");
            break;
        }
    }

    script.checkStack(state);
    state.SetItemsProcessed(state.iterations() * count);
}

void iterate(benchmark::State& state) {
    runIterate(state, [](sqwrap::Table& table) {
        int64_t sum = 0;
        for (const auto& [key, value] : table) {
            sum += value.value<int64_t>().value_or(0);
        }
        return sum;
    });
}

void rawIterate(benchmark::State& state) {
    runIterate(state, [](sqwrap::Table& table) {
        HSQUIRRELVM vm = sqwrap::ScopedVm::get();
        sq_pushobject(vm, table.handle());
        sq_pushnull(vm);

        int64_t sum = 0;
        while (SQ_SUCCEEDED(sq_next(vm, -2))) {
            SQInteger value = 0;
            sq_getinteger(vm, -1, &value);
            sum += value;
            sq_pop(vm, 2);
        }

        sq_pop(vm, 2);
        return sum;
    });
}

SQUnsignedInteger references(const sqwrap::Table& table) {
    HSQOBJECT object = table.handle();
    return sq_getrefcount(sqwrap::ScopedVm::get(), &object);
}

void copyTable(benchmark::State& state) {
    Script script;
    const sqwrap::Table table = script.vm->newTable();
    const SQUnsignedInteger before = references(table);

    {
        const sqwrap::Table copy(table);
        if (references(copy) != before + 1) {
            state.SkipWithError("The copy did not take a reference");
        }
    }

    for (auto _ : state) {
        sqwrap::Table copy(table);
        benchmark::DoNotOptimize(copy);
    }

    if (references(table) != before) {
        state.SkipWithError("The copies did not release their references");
    }
    script.checkStack(state);

    state.SetItemsProcessed(state.iterations());
}

void rawCopyTable(benchmark::State& state) {
    Script script;
    const sqwrap::Table table = script.vm->newTable();
    HSQUIRRELVM vm = sqwrap::ScopedVm::get();
    const SQUnsignedInteger before = references(table);

    for (auto _ : state) {
        HSQOBJECT copy = table.handle();
        sq_addref(vm, &copy);
        benchmark::DoNotOptimize(copy);
        sq_release(vm, &copy);
    }

    if (references(table) != before) {
        state.SkipWithError("The copies did not release their references");
    }
    script.checkStack(state);

    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(tableSet);
BENCHMARK(rawTableSet);
BENCHMARK(tableGetHit);
BENCHMARK(rawTableGetHit);
BENCHMARK(tableGetMiss);
BENCHMARK(rawTableGetMiss);
BENCHMARK(arraySet);
BENCHMARK(rawArraySet);
BENCHMARK(arrayGet);
BENCHMARK(rawArrayGet);
BENCHMARK(iterate)->Range(8, 4096);
BENCHMARK(rawIterate)->Range(8, 4096);
BENCHMARK(copyTable);
BENCHMARK(rawCopyTable);
} // namespace
