#pragma once

#include <enum_limits.h>

#include <cstdint>
#include <random>
#include <vector>

/** @brief Seed of the random values. */
constexpr uint32_t RandomSeed = 0x5eed;
/** @brief Number of distinct keys. */
constexpr int ValueCount = 128;

/** @brief Key type of the benchmarks, without enumerators. */
enum class Value : int {};

/** @brief Makes the values [0, ValueCount) the range of Value. */
template <> struct enums::EnumLimits<Value> {
    /** @brief Lowest key. */
    static constexpr std::intmax_t first = 0;
    /** @brief One past the highest key. */
    static constexpr std::intmax_t end = ValueCount;
};

/**
 * @brief Draws random values to use as keys.
 * @param count Number of values
 * @return the values, with repetitions
 */
inline std::vector<Value> randomValues(size_t count) {
    std::mt19937 random(RandomSeed);
    std::vector<Value> values(count);
    for (Value& value : values) {
        value = static_cast<Value>(random() % ValueCount);
    }

    return values;
}
