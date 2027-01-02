#pragma once

#include <climits>
#include <concepts>
#include <cstddef>
#include <type_traits>

namespace hash {

/**
 * @brief Shrinks an integer by XOR-ing together consecutive pieces of the result's width.
 * @details Starting at the lowest bits, value is cut into pieces of the size of T, which are XOR-ed together. With
 * equal sizes the value is returned unchanged.
 * @param value The value to shrink; a signed value is treated as its unsigned bit pattern
 * @return the folded value
 * @attention With libstdc++, 128-bit integers are std::integral only with GNU extensions: -std=gnu++20 accepts them,
 * -std=c++20 rejects them. libc++ always accepts them.
 */
template <std::integral T, std::integral V>
    requires(sizeof(T) <= sizeof(V) && !std::same_as<T, bool> && !std::same_as<V, bool>)
constexpr T xorFold(V value) noexcept;

template <std::integral T, std::integral V>
    requires(sizeof(T) <= sizeof(V) && !std::same_as<T, bool> && !std::same_as<V, bool>)
constexpr T xorFold(V value) noexcept {
    using Bits = std::make_unsigned_t<V>;
    using Result = std::make_unsigned_t<T>;
    const Bits bits = static_cast<Bits>(value);
    Result result = 0;
    for (std::size_t shift = 0; shift < sizeof(V) * CHAR_BIT; shift += sizeof(T) * CHAR_BIT) {
        result = static_cast<Result>(result ^ static_cast<Result>(bits >> shift));
    }
    return static_cast<T>(result);
}

} // namespace hash
