#pragma once

#include "concepts.h"
#include "int128.h"

#include <cstdint>
#include <tuple>
#include <type_traits>

namespace testtypes {

/** @brief Appends to the tuple List each of Ts that it does not hold. */
template <typename List, typename... Ts> struct Unique {
    using type = List;
};

/** @brief Handles the first remaining type and recurses on the rest. */
template <typename... Seen, typename T, typename... Rest> struct Unique<std::tuple<Seen...>, T, Rest...> {
    using type = typename Unique<
        std::conditional_t<(std::is_same_v<Seen, T> || ...), std::tuple<Seen...>, std::tuple<Seen..., T>>,
        Rest...>::type;
};

/** @brief A tuple of Ts with duplicates removed. */
template <typename... Ts> using UniqueTuple = typename Unique<std::tuple<>, Ts...>::type;

/**
 * @brief The standard integer types without duplicates.
 * @details long and long long are listed because one of them is never behind int64_t.
 */
using Standard =
    UniqueTuple<std::int8_t, std::uint8_t, std::int16_t, std::uint16_t, std::int32_t, std::uint32_t, std::int64_t,
                std::uint64_t, long, unsigned long, long long, unsigned long long, std::int_least8_t,
                std::uint_least8_t, std::int_least16_t, std::uint_least16_t, std::int_least32_t, std::uint_least32_t,
                std::int_least64_t, std::uint_least64_t, std::int_fast8_t, std::uint_fast8_t, std::int_fast16_t,
                std::uint_fast16_t, std::int_fast32_t, std::uint_fast32_t, std::int_fast64_t, std::uint_fast64_t,
                std::intmax_t, std::uintmax_t, std::intptr_t, std::uintptr_t>;

/** @brief The available 128-bit types of int128.h. */
using Int128 = decltype(std::tuple_cat(
#ifdef CPPUTILS_INT128
    std::tuple<int128_t>{},
#endif
#ifdef CPPUTILS_UINT128
    std::tuple<uint128_t>{},
#endif
    std::tuple<>{}));

#ifdef CPPUTILS_TEST_BITINT
/** @brief _BitInt types of several widths, signed and unsigned. */
using BitInt = std::tuple<_BitInt(8), unsigned _BitInt(8), _BitInt(16), unsigned _BitInt(16), _BitInt(32),
                          unsigned _BitInt(32), _BitInt(64), unsigned _BitInt(64), _BitInt(128), unsigned _BitInt(128)>;
#else
/** @brief Empty, since _BitInt is not tested. */
using BitInt = std::tuple<>;
#endif

/** @brief Every tested integer type. */
using All = decltype(std::tuple_cat(Standard{}, Int128{}, BitInt{}));

} // namespace testtypes
