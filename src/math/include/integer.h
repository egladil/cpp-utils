#pragma once

#include "concepts.h"

#include <cassert>
#include <concepts>
#include <type_traits>
#include <utility>

namespace math {

/**
 * @brief Raises an integer to an integer power.
 * @details Iterative. Any base to the power 0, including 0, is 1. A negative exponent gives 1 / base^-exponent
 * truncated toward zero: 1 for base 1, 1 or -1 for base -1, and 0 for larger magnitudes. Intermediate values do not
 * overflow unless the result does.
 * @param base The base
 * @param exponent The exponent
 * @return base raised to exponent
 * @attention 0 with a negative exponent is not allowed. Signed overflow is undefined behaviour for int, wider types and
 * _BitInt; signed char and short wrap.
 */
template <Integer T> constexpr T ipow(T base, T exponent) noexcept;

namespace detail {

/**
 * @brief Multiplies like std::multiplies, without the overflow that promotion to int adds.
 */
struct Multiplies {
    /**
     * @brief The product of a and b.
     * @param a Left factor
     * @param b Right factor
     * @return a * b; for unsigned types narrower than int, reduced modulo their range
     */
    template <typename A, typename B> constexpr decltype(auto) operator()(A&& a, B&& b) const {
        using V = std::remove_cvref_t<A>;
        if constexpr (std::is_same_v<V, std::remove_cvref_t<B>> && std::unsigned_integral<V> &&
                      sizeof(V) < sizeof(unsigned)) {
            return static_cast<V>(static_cast<unsigned>(a) * static_cast<unsigned>(b));
        } else {
            return std::forward<A>(a) * std::forward<B>(b);
        }
    }
};

} // namespace detail

template <Integer T> constexpr T ipow(T base, T exponent) noexcept {
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);
    if constexpr (isSignedInteger<T>) {
        if (exponent < zero) {
            assert(base != zero);
            if (base == one) {
                return one;
            }
            if (base == static_cast<T>(-1)) {
                return (exponent & one) == zero ? one : base;
            }
            return zero;
        }
    }

    const detail::Multiplies multiply;

    T result = one;
    while (exponent > zero) {
        if ((exponent & one) != zero) {
            result = static_cast<T>(multiply(result, base));
        }
        exponent = static_cast<T>(exponent >> 1);
        if (exponent > zero) {
            base = static_cast<T>(multiply(base, base));
        }
    }
    return result;
}

} // namespace math
