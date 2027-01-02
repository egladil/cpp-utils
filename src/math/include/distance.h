#pragma once

#include "functions.h"

#include <cstdint>

namespace math {

/**
 * @brief Squared Euclidean distance between two 2D points.
 * @details Each point is anything that a structured binding splits into exactly two numbers, such as std::pair,
 * std::array<T, 2> or Vector<T, 2>. The coordinates are converted to double before subtracting.
 * @param a One point
 * @param b The other point
 * @return the squared distance
 */
template <typename T, typename T2> constexpr double distanceXySquared(const T& a, const T2& b);

/**
 * @brief Euclidean distance between two 2D points.
 * @param a One point, as for distanceXySquared
 * @param b The other point
 * @return the distance
 */
template <typename T, typename T2> constexpr double distanceXy(const T& a, const T2& b);

/**
 * @brief Reciprocal of the squared distance between two 2D points.
 * @param a One point, as for distanceXySquared
 * @param b The other point
 * @return the reciprocal, or infinity if the points coincide
 * @attention Coinciding points divide by zero, which is not allowed in a constant expression.
 */
template <typename T, typename T2> constexpr double invDistanceXySquared(const T& a, const T2& b);

/**
 * @brief Reciprocal of the distance between two 2D points.
 * @param a One point, as for distanceXySquared
 * @param b The other point
 * @return the reciprocal, or infinity if the points coincide
 * @attention Coinciding points divide by zero, which is not allowed in a constant expression.
 */
template <typename T, typename T2> constexpr double invDistanceXy(const T& a, const T2& b);

namespace detail {

/**
 * @brief Converts a number to double.
 * @details A type without a conversion to double, such as the 128-bit classes of MSVC, is converted from its two 64-bit
 * halves.
 * @param value The number
 * @return the value as a double
 */
template <typename T> constexpr double toDouble(const T& value) {
    if constexpr (requires { static_cast<double>(value); }) {
        return static_cast<double>(value);
    } else {
        if constexpr (isSignedInteger<T>) {
            if (value < static_cast<T>(0)) {
                return -(toDouble(static_cast<T>(~value)) + 1.0);
            }
        }
        return static_cast<double>(static_cast<std::uint64_t>(value >> 64)) * 0x1p64 +
               static_cast<double>(static_cast<std::uint64_t>(value));
    }
}

} // namespace detail

template <typename T, typename T2> constexpr double distanceXySquared(const T& a, const T2& b) {
    const auto& [ax, ay] = a;
    const auto& [bx, by] = b;
    const double dx = detail::toDouble(ax) - detail::toDouble(bx);
    const double dy = detail::toDouble(ay) - detail::toDouble(by);
    return dx * dx + dy * dy;
}

template <typename T, typename T2> constexpr double distanceXy(const T& a, const T2& b) {
    return math::sqrt(distanceXySquared(a, b));
}

template <typename T, typename T2> constexpr double invDistanceXySquared(const T& a, const T2& b) {
    return 1.0 / distanceXySquared(a, b);
}

template <typename T, typename T2> constexpr double invDistanceXy(const T& a, const T2& b) {
    return 1.0 / distanceXy(a, b);
}

} // namespace math
