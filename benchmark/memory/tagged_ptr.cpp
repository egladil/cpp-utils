#include <benchmark/benchmark.h>

#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include <stdint.h>
#include <utility>
#include <vector>

#include <tagged_ptr.h>

namespace {
constexpr uint32_t RandomSeed = 0x5eed;
constexpr size_t PointerCount = 1024;

using Value = uint64_t;
using Tagged = memory::TaggedPtr<Value>;

struct TaggedNode {
    memory::TaggedPtr<TaggedNode, 8, alignof(void*)> next;
    Value value;
};

struct RawNode {
    RawNode* next;
    Value value;
};

std::vector<Value> randomValues(size_t count) {
    std::mt19937 random(RandomSeed);

    std::vector<Value> values(count);
    for (auto& value : values) {
        value = random();
    }

    return values;
}

std::vector<size_t> randomOrder(size_t count) {
    std::mt19937 random(RandomSeed);

    std::vector<size_t> order(count);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), random);

    return order;
}

template <typename TPointer> std::vector<TPointer> randomPointers(std::vector<Value>& values) {
    std::mt19937 random(RandomSeed);

    std::vector<TPointer> pointers;
    pointers.reserve(values.size());
    for (const size_t index : randomOrder(values.size())) {
        if constexpr (std::is_same_v<TPointer, Tagged>) {
            pointers.emplace_back(&values[index], random() & ((1u << Tagged::tagBits) - 1));
        } else {
            pointers.emplace_back(&values[index]);
        }
    }

    return pointers;
}

template <typename TPointer> void dereference(benchmark::State& state) {
    std::vector<Value> values = randomValues(PointerCount);
    const std::vector<TPointer> pointers = randomPointers<TPointer>(values);

    for (auto _ : state) {
        benchmark::DoNotOptimize(pointers.data());

        Value sum = 0;
        for (const auto& pointer : pointers) {
            sum += *pointer;
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * PointerCount);
}

void readTag(benchmark::State& state) {
    std::vector<Value> values = randomValues(PointerCount);
    const std::vector<Tagged> pointers = randomPointers<Tagged>(values);

    for (auto _ : state) {
        benchmark::DoNotOptimize(pointers.data());

        uintptr_t sum = 0;
        for (const auto& pointer : pointers) {
            sum += pointer.tag();
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * PointerCount);
}

void writeTag(benchmark::State& state) {
    std::vector<Value> values = randomValues(PointerCount);
    std::vector<Tagged> pointers = randomPointers<Tagged>(values);
    const std::vector<Value> tags = randomValues(PointerCount);

    for (auto _ : state) {
        benchmark::DoNotOptimize(tags.data());

        for (size_t i = 0; i < PointerCount; ++i) {
            pointers[i].tag() = tags[i];
        }
        benchmark::DoNotOptimize(pointers.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * PointerCount);
}

void replacePointer(benchmark::State& state) {
    std::vector<Value> values = randomValues(PointerCount);
    std::vector<Tagged> pointers = randomPointers<Tagged>(values);
    const std::vector<Value*> targets = randomPointers<Value*>(values);

    for (auto _ : state) {
        benchmark::DoNotOptimize(targets.data());

        for (size_t i = 0; i < PointerCount; ++i) {
            pointers[i] = targets[i];
        }
        benchmark::DoNotOptimize(pointers.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * PointerCount);
}

template <typename TNode> void walkList(benchmark::State& state) {
    const size_t count = state.range(0);
    const std::vector<size_t> order = randomOrder(count);
    const std::vector<Value> values = randomValues(count);

    std::vector<TNode> nodes(count);
    for (size_t i = 0; i < count; ++i) {
        TNode& node = nodes[order[i]];
        node.next = i + 1 < count ? &nodes[order[i + 1]] : nullptr;
        node.value = values[i];

        if constexpr (std::is_same_v<TNode, TaggedNode>) {
            node.next.tag() = values[i] & 0xff;
        }
    }

    TNode* first = &nodes[order[0]];

    for (auto _ : state) {
        benchmark::DoNotOptimize(first);

        Value sum = 0;
        for (const TNode* node = first; node != nullptr; node = node->next) {
            sum += node->value;
        }
        benchmark::DoNotOptimize(sum);
    }

    state.SetItemsProcessed(state.iterations() * count);
}

Value* rawPointer(const std::unique_ptr<Value>& pointer) {
    return pointer.get();
}

Value* rawPointer(const memory::TaggedUniquePtr<Value>& pointer) {
    return pointer.get().get();
}

template <typename TUnique> void createAndDestroy(benchmark::State& state) {
    Value value = 17;

    for (auto _ : state) {
        benchmark::DoNotOptimize(value);

        TUnique pointer(new Value(value));
        Value* raw = rawPointer(pointer);
        benchmark::DoNotOptimize(raw);
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations());
}

template <typename TUnique> void moveAssign(benchmark::State& state) {
    std::vector<TUnique> source;
    source.reserve(PointerCount);
    for (const Value value : randomValues(PointerCount)) {
        source.emplace_back(new Value(value));
    }
    std::vector<TUnique> destination(PointerCount);

    for (auto _ : state) {
        for (size_t i = 0; i < PointerCount; ++i) {
            destination[i] = std::move(source[i]);
        }
        benchmark::DoNotOptimize(destination.data());
        benchmark::ClobberMemory();

        for (size_t i = 0; i < PointerCount; ++i) {
            source[i] = std::move(destination[i]);
        }
        benchmark::DoNotOptimize(source.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * PointerCount * 2);
}

void listSizes(benchmark::Benchmark* benchmark) {
    benchmark->Range(64, 64 << 10);
}

BENCHMARK(dereference<Value*>);
BENCHMARK(dereference<Tagged>);
BENCHMARK(readTag);
BENCHMARK(writeTag);
BENCHMARK(replacePointer);
BENCHMARK(walkList<RawNode>)->Apply(listSizes);
BENCHMARK(walkList<TaggedNode>)->Apply(listSizes);
BENCHMARK(createAndDestroy<std::unique_ptr<Value>>);
BENCHMARK(createAndDestroy<memory::TaggedUniquePtr<Value>>);
BENCHMARK(moveAssign<std::unique_ptr<Value>>);
BENCHMARK(moveAssign<memory::TaggedUniquePtr<Value>>);
} // namespace
