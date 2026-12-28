#include <benchmark/benchmark.h>

#include <random>
#include <stdint.h>
#include <vector>

#include <int128.h>

namespace {
constexpr uint32_t RandomSeed = 0x5eed;

constexpr size_t OperandCount = 4096;

template <typename T> constexpr bool IsSigned = static_cast<T>(-1) < static_cast<T>(0);

template <typename T> constexpr int ValueBits = static_cast<int>(sizeof(T) * 8) - (IsSigned<T> ? 1 : 0);

template <typename T> T randomValue(std::mt19937& random, int bits) {
    T value = 0;
    for (size_t i = 0; i < sizeof(T) / sizeof(uint32_t); ++i) {
        value = static_cast<T>(value << 16);
        value = static_cast<T>(value << 16);
        value = static_cast<T>(value | static_cast<T>(static_cast<uint32_t>(random())));
    }

    if (value < static_cast<T>(0)) {
        value = static_cast<T>(~value);
    }
    value = static_cast<T>(value >> (ValueBits<T> - bits));

    if constexpr (IsSigned<T>) {
        if (random() & 1) {
            value = static_cast<T>(-value);
        }
    }

    return value;
}

int randomBetween(std::mt19937& random, int first, int last) {
    return first + static_cast<int>(random() % (last - first + 1));
}

template <typename T, typename TRhs, typename Op, typename Lhs, typename Rhs>
void runBinary(benchmark::State& state, Op op, Lhs makeLhs, Rhs makeRhs) {
    std::mt19937 random(RandomSeed);

    std::vector<T> lhs(OperandCount);
    std::vector<TRhs> rhs(OperandCount);
    for (size_t i = 0; i < OperandCount; ++i) {
        lhs[i] = makeLhs(random);
        rhs[i] = makeRhs(random);
    }

    for (auto _ : state) {
        benchmark::DoNotOptimize(lhs.data());
        benchmark::DoNotOptimize(rhs.data());

        for (size_t i = 0; i < OperandCount; ++i) {
            T result = op(lhs[i], rhs[i]);
            benchmark::DoNotOptimize(result);
        }
    }

    state.SetItemsProcessed(state.iterations() * OperandCount);
}

template <typename T, typename Op> void runAdditive(benchmark::State& state, Op op) {
    const auto operand = [](std::mt19937& random) { return randomValue<T>(random, ValueBits<T> - 1); };

    runBinary<T, T>(state, op, operand, operand);
}

template <typename T> void add(benchmark::State& state) {
    runAdditive<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs + rhs); });
}

template <typename T> void subtract(benchmark::State& state) {
    runAdditive<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs - rhs); });
}

template <typename T> void multiply(benchmark::State& state) {
    const auto operand = [](std::mt19937& random) { return randomValue<T>(random, ValueBits<T> / 2); };

    runBinary<T, T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs * rhs); }, operand, operand);
}

template <typename T, typename Op> void runDivision64(benchmark::State& state, Op op) {
    constexpr int Bits = IsSigned<T> ? 63 : 64;

    runBinary<T, T>(
        state, op, [](std::mt19937& random) { return randomValue<T>(random, Bits); },
        [](std::mt19937& random) {
            const T value = randomValue<T>(random, randomBetween(random, 1, Bits));
            return value == static_cast<T>(0) ? static_cast<T>(1) : value;
        });
}

template <typename T, typename Op> void runDivision128(benchmark::State& state, Op op) {
    static_assert(sizeof(T) == 16);

    runBinary<T, T>(
        state, op, [](std::mt19937& random) { return randomValue<T>(random, ValueBits<T>); },
        [](std::mt19937& random) {
            const int bits = randomBetween(random, 65, ValueBits<T>);
            T value = randomValue<T>(random, bits - 1);
            const T top = static_cast<T>(static_cast<T>(1) << (bits - 1));
            return static_cast<T>(value < static_cast<T>(0) ? value - top : value + top);
        });
}

template <typename T> void divide64(benchmark::State& state) {
    runDivision64<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs / rhs); });
}

template <typename T> void modulo64(benchmark::State& state) {
    runDivision64<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs % rhs); });
}

template <typename T> void divide128(benchmark::State& state) {
    runDivision128<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs / rhs); });
}

template <typename T> void modulo128(benchmark::State& state) {
    runDivision128<T>(state, [](T lhs, T rhs) { return static_cast<T>(lhs % rhs); });
}

template <typename T, typename Op> void runShift(benchmark::State& state, Op op) {
    runBinary<T, int>(
        state, op, [](std::mt19937& random) { return randomValue<T>(random, ValueBits<T>); },
        [](std::mt19937& random) { return randomBetween(random, 0, static_cast<int>(sizeof(T) * 8) - 1); });
}

template <typename T> void shiftLeft(benchmark::State& state) {
    runShift<T>(state, [](T lhs, int rhs) { return static_cast<T>(lhs << rhs); });
}

template <typename T> void shiftRight(benchmark::State& state) {
    runShift<T>(state, [](T lhs, int rhs) { return static_cast<T>(lhs >> rhs); });
}

#define BENCHMARK_OPERATIONS(T)                                                                                        \
    BENCHMARK(add<T>);                                                                                                 \
    BENCHMARK(subtract<T>);                                                                                            \
    BENCHMARK(multiply<T>);                                                                                            \
    BENCHMARK(divide64<T>);                                                                                            \
    BENCHMARK(modulo64<T>);                                                                                            \
    BENCHMARK(shiftLeft<T>);                                                                                           \
    BENCHMARK(shiftRight<T>)

#define BENCHMARK_WIDE_OPERATIONS(T)                                                                                   \
    BENCHMARK(divide128<T>);                                                                                           \
    BENCHMARK(modulo128<T>)

BENCHMARK_OPERATIONS(int64_t);
BENCHMARK_OPERATIONS(uint64_t);

#ifdef CPPUTILS_INT128
BENCHMARK_OPERATIONS(int128_t);
BENCHMARK_WIDE_OPERATIONS(int128_t);
#endif
#ifdef CPPUTILS_UINT128
BENCHMARK_OPERATIONS(uint128_t);
BENCHMARK_WIDE_OPERATIONS(uint128_t);
#endif
} // namespace
