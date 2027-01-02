#pragma once

#include <magic_enum/magic_enum.hpp>

#include <cstdint>
#include <type_traits>

namespace enums {

namespace detail {

/**
 * @brief Lowest enumerator value that magic_enum finds in E.
 * @return the value, or 0 if it finds no enumerator
 */
template <typename E> consteval std::intmax_t magicEnumFirst();

/**
 * @brief One past the highest enumerator value that magic_enum finds in E.
 * @return one past the value, or 0 if it finds no enumerator
 */
template <typename E> consteval std::intmax_t magicEnumEnd();

} // namespace detail

/**
 * @brief The half-open range of integer values that an enum spans.
 * @details `first` is the lowest value and `end` is one past the highest. Both are std::intmax_t, so that an enum using
 * its whole underlying type can be described. An empty range has `first == end`. By default the lowest and highest
 * enumerator found by magic_enum give the range, and an enum without enumerators gives 0 and 0.
 *
 * Specialise it to override the range, either for one enum (`template <> struct EnumLimits<Color>`) or for a group of
 * enums (`template <typename T> requires X<T> struct EnumLimits<T>`). A specialisation provides both members as
 * `static constexpr std::intmax_t`, with `first <= end` and every value in the range representable in the underlying
 * type. All types in this library take their range from this trait.
 * @attention magic_enum only sees enumerators within its configured range, by default [-128, 127] (from 0 for unsigned
 * types). Enumerators outside it are silently ignored, so larger enums need magic_enum::customize::enum_range or a
 * specialisation of EnumLimits.
 * @attention Without a specialisation, a `Count` enumerator is an ordinary value and is part of the range.
 * @attention The range includes any unnamed values in gaps between enumerators.
 */
template <typename E> struct EnumLimits {
    /** @brief Lowest value of the range. */
    static constexpr std::intmax_t first = detail::magicEnumFirst<E>();
    /** @brief One past the highest value of the range. */
    static constexpr std::intmax_t end = detail::magicEnumEnd<E>();
};

namespace detail {

template <typename E> consteval std::intmax_t magicEnumFirst() {
    if constexpr (magic_enum::enum_count<E>() == 0) {
        return 0;
    } else {
        return static_cast<std::intmax_t>(magic_enum::enum_integer(magic_enum::enum_values<E>().front()));
    }
}

template <typename E> consteval std::intmax_t magicEnumEnd() {
    if constexpr (magic_enum::enum_count<E>() == 0) {
        return 0;
    } else {
        return static_cast<std::intmax_t>(magic_enum::enum_integer(magic_enum::enum_values<E>().back())) + 1;
    }
}

} // namespace detail

} // namespace enums
