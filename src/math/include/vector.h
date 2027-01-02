#pragma once

#include "concepts.h"
#include "functions.h"
#include "integer.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <ranges>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

#if defined(__GNUC__) || defined(__clang__)
#define CPPUTILS_MAY_ALIAS __attribute__((may_alias))
#else
#define CPPUTILS_MAY_ALIAS
#endif

namespace math {

/**
 * @brief Source elements of a 2D rearrange, one letter for each result element.
 */
enum class ElementOrder2d {
    /** @brief Takes x, x. */
    Xx,
    /** @brief Takes x, y. */
    Xy,

    /** @brief Takes y, x. */
    Yx,
    /** @brief Takes y, y. */
    Yy,
};

/**
 * @brief Source elements of a 3D rearrange, one letter for each result element.
 */
enum class ElementOrder3d {
    /** @brief Takes x, x, x. */
    Xxx,
    /** @brief Takes x, x, y. */
    Xxy,
    /** @brief Takes x, x, z. */
    Xxz,

    /** @brief Takes x, y, x. */
    Xyx,
    /** @brief Takes x, y, y. */
    Xyy,
    /** @brief Takes x, y, z. */
    Xyz,

    /** @brief Takes x, z, x. */
    Xzx,
    /** @brief Takes x, z, y. */
    Xzy,
    /** @brief Takes x, z, z. */
    Xzz,

    /** @brief Takes y, x, x. */
    Yxx,
    /** @brief Takes y, x, y. */
    Yxy,
    /** @brief Takes y, x, z. */
    Yxz,

    /** @brief Takes y, y, x. */
    Yyx,
    /** @brief Takes y, y, y. */
    Yyy,
    /** @brief Takes y, y, z. */
    Yyz,

    /** @brief Takes y, z, x. */
    Yzx,
    /** @brief Takes y, z, y. */
    Yzy,
    /** @brief Takes y, z, z. */
    Yzz,

    /** @brief Takes z, x, x. */
    Zxx,
    /** @brief Takes z, x, y. */
    Zxy,
    /** @brief Takes z, x, z. */
    Zxz,

    /** @brief Takes z, y, x. */
    Zyx,
    /** @brief Takes z, y, y. */
    Zyy,
    /** @brief Takes z, y, z. */
    Zyz,

    /** @brief Takes z, z, x. */
    Zzx,
    /** @brief Takes z, z, y. */
    Zzy,
    /** @brief Takes z, z, z. */
    Zzz,
};

namespace detail {

/**
 * @brief Whether the range constructor of Vector moves elements out of a TRange argument.
 * @details True for an rvalue that is neither a view nor a borrowed range.
 */
template <typename TRange>
inline constexpr bool movesFromRange =
    !std::is_lvalue_reference_v<TRange> && !std::ranges::view<std::remove_cvref_t<TRange>> &&
    !std::ranges::borrowed_range<std::remove_cvref_t<TRange>>;

/** @brief Whether T is an arithmetic, enum or Integer type, ignoring cv and reference. */
template <typename T>
inline constexpr bool isScalarArgument = std::is_arithmetic_v<std::remove_cvref_t<T>> ||
                                         std::is_enum_v<std::remove_cvref_t<T>> || Integer<std::remove_cvref_t<T>>;

/** @brief Whether T is a class type, other than an Integer one, ignoring cv and reference. */
template <typename T>
inline constexpr bool isClassArgument = std::is_class_v<std::remove_cvref_t<T>> && !isScalarArgument<T>;

/**
 * @brief Returns its argument, so that the caller converts implicitly to T.
 * @param value The converted value
 * @return value
 */
template <typename T> constexpr T implicitlyConverted(std::type_identity_t<T> value) {
    return value;
}

} // namespace detail

/**
 * @brief A fixed-size mathematical vector of N elements with element-wise arithmetic.
 * @details The elements are stored as std::array<T, N> and the container members behave as those of std::array.
 * Arithmetic operators act element by element, and a scalar operand stands for a vector with every element equal
 * to it. A Vector is aligned as T, even where std::array<T, N> is not: MSVC's standard library packs it to 8 bytes
 * unless T is declared with alignas, which affects the __int128 of clang-cl.
 * @attention operator* is element-wise; use dot or cross for the products.
 * @attention Unlike std::array, it is not an aggregate: a braced list of elements calls the initializer_list
 * constructor, which needs exactly N of them. There are no ordering operators, so std::map and std::set need a
 * comparator to use it as a key.
 */
template <typename T, std::size_t N> class alignas(T) CPPUTILS_MAY_ALIAS Vector {
  private:
    using TStorage = std::array<T, N>;

    static_assert(N == 0 || (sizeof(TStorage) == N * sizeof(T) && alignof(TStorage) <= alignof(T)),
                  "Vector must be laid out as T[N], asVector depends on it");

  public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using iterator = typename TStorage::iterator;
    using const_iterator = typename TStorage::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    /**
     * @brief Creates a vector of value-initialised elements.
     */
    constexpr Vector() = default;

    /**
     * @brief Copies a vector.
     * @param other The source
     */
    constexpr Vector(const Vector& other) = default;

    /**
     * @brief Moves a vector.
     * @param other The source
     */
    constexpr Vector(Vector&& other) = default;

    /**
     * @brief Creates a vector from exactly N elements.
     * @param values The elements
     * @attention A list of another length asserts; without assertions it is padded with value-initialised elements
     * or truncated.
     */
    constexpr Vector(std::initializer_list<T> values) {
        assert(values.size() == N);
        std::copy_n(values.begin(), (std::min)(values.size(), N), this->values.begin());
    }

    /**
     * @brief Creates a vector with every element equal to value.
     * @param value The value
     */
    explicit constexpr Vector(const T& value) { values.fill(value); }

    /**
     * @brief Creates a vector from its N elements, given in parentheses.
     * @param args One arithmetic, Integer or enum value per element, implicitly convertible to T
     * @attention Parentheses convert where braces reject narrowing: Vector<int, 2>(1.5, 2.5) truncates.
     */
    template <typename... Args>
        requires(N >= 2 && sizeof...(Args) == N && (detail::isScalarArgument<Args> && ...)) &&
                (std::convertible_to<Args, T> && ...)
    explicit constexpr Vector(Args... args) : values{static_cast<T>(args)...} {}

    /**
     * @brief Creates a vector of scalars from N arguments, at least one of a class type.
     * @details Only for arithmetic and Integer T. Each argument is a scalar or a class that converts implicitly to T.
     * @param args One value per element
     * @attention A bit-field cannot be passed together with an argument of a class type.
     */
    template <typename... Args>
        requires(N >= 2 && sizeof...(Args) == N && (std::is_arithmetic_v<T> || Integer<T>)) &&
                (detail::isClassArgument<Args> || ...) &&
                ((detail::isScalarArgument<Args> || detail::isClassArgument<Args>) && ...) &&
                (std::convertible_to<Args, T> && ...)
    explicit constexpr Vector(Args&&... args) : values{detail::implicitlyConverted<T>(std::forward<Args>(args))...} {}

    /**
     * @brief Creates a vector from the first N elements of a range.
     * @details A shorter range is padded with value-initialised elements and a longer one truncated.
     * @param range The source, moved from only if it is an rvalue that is neither a view nor a borrowed range
     */
    template <std::ranges::sized_range TRange>
        requires(!std::same_as<std::remove_cvref_t<TRange>, Vector>) &&
                std::is_assignable_v<
                    T&, std::conditional_t<!detail::movesFromRange<TRange>, std::ranges::range_reference_t<TRange>,
                                           std::ranges::range_rvalue_reference_t<TRange>>>
    explicit constexpr Vector(TRange&& range) {
        const std::size_t count = (std::min)(static_cast<std::size_t>(std::ranges::size(range)), N);
        auto it = std::ranges::begin(range);
        for (std::size_t i = 0; i < count; ++i, ++it) {
            if constexpr (detail::movesFromRange<TRange>) {
                values[i] = std::ranges::iter_move(it);
            } else {
                values[i] = *it;
            }
        }
    }

    /**
     * @brief Copies a vector.
     * @param other The source
     * @return this vector
     */
    constexpr Vector& operator=(const Vector& other) = default;

    /**
     * @brief Moves a vector.
     * @param other The source
     * @return this vector
     */
    constexpr Vector& operator=(Vector&& other) = default;

    /**
     * @brief Element 0.
     * @return the element
     */
    constexpr T& x()
        requires(N >= 1)
    {
        return values[0];
    }

    /**
     * @brief Element 0.
     * @return the element
     */
    constexpr const T& x() const
        requires(N >= 1)
    {
        return values[0];
    }

    /**
     * @brief Element 1.
     * @return the element
     */
    constexpr T& y()
        requires(N >= 2)
    {
        return values[1];
    }

    /**
     * @brief Element 1.
     * @return the element
     */
    constexpr const T& y() const
        requires(N >= 2)
    {
        return values[1];
    }

    /**
     * @brief Element 2.
     * @return the element
     */
    constexpr T& z()
        requires(N >= 3)
    {
        return values[2];
    }

    /**
     * @brief Element 2.
     * @return the element
     */
    constexpr const T& z() const
        requires(N >= 3)
    {
        return values[2];
    }

    /**
     * @brief Element 3.
     * @return the element
     */
    constexpr T& w()
        requires(N >= 4)
    {
        return values[3];
    }

    /**
     * @brief Element 3.
     * @return the element
     */
    constexpr const T& w() const
        requires(N >= 4)
    {
        return values[3];
    }

    /**
     * @brief Sum of the elements.
     * @return the sum
     */
    constexpr T sum() const
        requires(N >= 1 && HasPlus<T>)
    {
        T result = values[0];
        for (std::size_t i = 1; i < N; ++i) {
            result = result + values[i];
        }
        return result;
    }

    /**
     * @brief Product of the elements.
     * @return the product
     */
    constexpr T prod() const
        requires(N >= 1 && HasMultiplies<T>)
    {
        T result = values[0];
        for (std::size_t i = 1; i < N; ++i) {
            result = static_cast<T>(detail::Multiplies{}(result, values[i]));
        }
        return result;
    }

    /**
     * @brief Dot product.
     * @param other The other vector
     * @return the product
     * @attention The result must fit in T. For int, wider signed types and signed _BitInt the products and partial sums
     * must fit too.
     */
    constexpr T dot(const Vector& other) const
        requires(N >= 1 && HasPlus<T> && HasMultiplies<T>)
    {
        return (*this * other).sum();
    }

    /**
     * @brief Cross product.
     * @param other The right operand
     * @return this cross other
     * @attention The result must fit in T. For int, wider signed types and signed _BitInt the products must fit too.
     */
    constexpr Vector cross(const Vector& other) const
        requires(N == 3 && HasMinus<T> && HasMultiplies<T>)
    {
        const Vector& a = *this;
        const Vector& b = other;
        const detail::Multiplies multiply;
        return {static_cast<T>(multiply(a[1], b[2]) - multiply(a[2], b[1])),
                static_cast<T>(multiply(a[2], b[0]) - multiply(a[0], b[2])),
                static_cast<T>(multiply(a[0], b[1]) - multiply(a[1], b[0]))};
    }

    /**
     * @brief Squared Euclidean length.
     * @return dot(*this)
     * @attention The result is computed in T, so the sum of the squares must fit in it.
     */
    constexpr T lengthSquared() const
        requires(N >= 1 && HasPlus<T> && HasMultiplies<T>)
    {
        return dot(*this);
    }

    /**
     * @brief Euclidean length.
     * @details For integers of at most 32 bits the squares are summed in 64 bits unsigned, otherwise in T.
     * @return the length, computed by math::sqrt
     * @attention For integral T the length is rounded down.
     * @attention The result is unspecified or undefined if the length does not fit in T, if the sum of squares does not
     * fit in 64 bits for elements of at most 32 bits, or if it does not fit in T for other elements.
     */
    constexpr T length() const
        requires(N >= 1 && HasPlus<T> && HasMultiplies<T> && HasMathSqrt<T>)
    {
        if constexpr (Integer<T> && sizeof(T) <= sizeof(std::uint32_t)) {
            std::uint64_t squares = 0;
            for (const T& value : values) {
                // Modulo 2^64 the square of a negative element is its true square.
                const auto wide = static_cast<std::uint64_t>(value);
                squares += wide * wide;
            }
            return static_cast<T>(math::sqrt(squares));
        } else {
            return math::sqrt(lengthSquared());
        }
    }

    /**
     * @brief The vector divided by its length.
     * @return the unit vector, for floating point T
     * @attention With integral T both the length and the quotients are truncated, so most results are zero vectors.
     * @attention A zero vector is not handled: floating point elements become NaN and integral ones divide by zero.
     * @attention Divides by length(), so its limits apply: the result is wrong where the length does not fit in T.
     */
    constexpr Vector normalized() const
        requires(N >= 1 && HasPlus<T> && HasMultiplies<T> && HasMathSqrt<T> && HasDivides<T>)
    {
        return *this / length();
    }

    /**
     * @brief Angle from the positive x axis, as std::atan2(y, x).
     * @details (1, 0) gives 0 and (0, 1) gives pi/2.
     * @return radians in [-pi, pi]
     * @attention Usable in constant expressions only where std::atan2 is.
     */
    constexpr T atan() const
        requires(N == 2 && std::floating_point<T>)
    {
        return std::atan2(values[1], values[0]);
    }

    /**
     * @brief Rounds each element down.
     * @return the rounded vector
     * @attention Usable in constant expressions only where std::floor is.
     */
    constexpr Vector floor() const
        requires std::floating_point<T>
    {
        return applyToCopy([](T value) { return std::floor(value); });
    }

    /**
     * @brief Rounds each element up.
     * @return the rounded vector
     * @attention Usable in constant expressions only where std::ceil is.
     */
    constexpr Vector ceil() const
        requires std::floating_point<T>
    {
        return applyToCopy([](T value) { return std::ceil(value); });
    }

    /**
     * @brief Rounds each element to nearest, halves away from zero.
     * @return the rounded vector
     * @attention Usable in constant expressions only where std::round is.
     */
    constexpr Vector round() const
        requires std::floating_point<T>
    {
        return applyToCopy([](T value) { return std::round(value); });
    }

    /**
     * @brief Element-wise smaller of two vectors.
     * @details Each element is std::min of the pair.
     * @param other The other vector
     * @return a vector of the smaller elements
     */
    constexpr Vector(min)(const Vector& other) const
        requires std::totally_ordered<T>
    {
        return applyToCopy(other, [](const T& a, const T& b) { return (std::min)(a, b); });
    }

    /**
     * @brief Element-wise larger of two vectors.
     * @details Each element is std::max of the pair.
     * @param other The other vector
     * @return a vector of the larger elements
     */
    constexpr Vector(max)(const Vector& other) const
        requires std::totally_ordered<T>
    {
        return applyToCopy(other, [](const T& a, const T& b) { return (std::max)(a, b); });
    }

    /**
     * @brief Copies into a vector of another size.
     * @return the vector, truncated or padded with value-initialised elements
     */
    template <std::size_t N2> constexpr Vector<T, N2> toVector() const { return Vector<T, N2>(values); }

    /**
     * @brief Views the first N2 elements as a smaller vector in place.
     * @details Writes through either vector are visible in the other. The class is marked may_alias on GCC and
     * Clang, so that the compiler does not assume the two are distinct objects.
     * @return a vector that shares this vector's memory
     * @attention The result is an alias, not a copy, and must not outlive this vector. Use toVector for a copy.
     * @attention Not usable in constant expressions.
     */
    template <std::size_t N2>
        requires(N2 <= N)
    Vector<T, N2>& asVector() noexcept {
        return *reinterpret_cast<Vector<T, N2>*>(this);
    }

    /**
     * @brief Views the first N2 elements as a smaller vector in place.
     * @details Writes through either vector are visible in the other. The class is marked may_alias on GCC and
     * Clang, so that the compiler does not assume the two are distinct objects.
     * @return a vector that shares this vector's memory
     * @attention The result is an alias, not a copy, and must not outlive this vector. Use toVector for a copy.
     * @attention Not usable in constant expressions.
     */
    template <std::size_t N2>
        requires(N2 <= N)
    const Vector<T, N2>& asVector() const noexcept {
        return *reinterpret_cast<const Vector<T, N2>*>(this);
    }

    /**
     * @brief Maps each element through a function.
     * @param op Called with each element
     * @return a vector of the results
     */
    template <typename F>
    constexpr auto transform(F&& op) const -> Vector<std::remove_cvref_t<std::invoke_result_t<F&, const T&>>, N> {
        Vector<std::remove_cvref_t<std::invoke_result_t<F&, const T&>>, N> result;
        for (std::size_t i = 0; i < N; ++i) {
            result[i] = std::invoke(op, values[i]);
        }
        return result;
    }

    /**
     * @brief Builds a vector by picking elements by index.
     * @param order Source index of each element, each below N
     * @return the rearranged vector
     */
    constexpr Vector rearrange(const std::array<std::size_t, N>& order) const {
        Vector result;
        for (std::size_t i = 0; i < N; ++i) {
            result.values[i] = values[order[i]];
        }
        return result;
    }

    /**
     * @brief Builds a vector by picking elements by index.
     * @param order Source index of each element, each below N
     * @return the rearranged vector
     */
    constexpr Vector rearrange(std::span<const std::size_t, N> order) const {
        Vector result;
        for (std::size_t i = 0; i < N; ++i) {
            result.values[i] = values[order[i]];
        }
        return result;
    }

    /**
     * @brief Picks elements by a named order.
     * @param order Source elements, for example Yx swaps them
     * @return the rearranged vector
     */
    constexpr Vector rearrange(ElementOrder2d order) const
        requires(N == 2)
    {
        const auto value = static_cast<std::size_t>(order);
        return rearrange(std::array<std::size_t, 2>{value / 2 % 2, value % 2});
    }

    /**
     * @brief Picks elements by a named order.
     * @param order Source elements, for example Yzx
     * @return the rearranged vector
     */
    constexpr Vector rearrange(ElementOrder3d order) const
        requires(N == 3)
    {
        const auto value = static_cast<std::size_t>(order);
        return rearrange(std::array<std::size_t, 3>{value / 9 % 3, value / 3 % 3, value % 3});
    }

    /**
     * @brief Converts each element with static_cast.
     * @return the converted vector
     */
    template <typename T2> constexpr Vector<T2, N> staticCast() const {
        return transform([](const T& value) { return static_cast<T2>(value); });
    }

    /**
     * @brief Converts each element with reinterpret_cast.
     * @return the converted vector
     */
    template <typename T2> Vector<T2, N> reinterpretCast() const {
        return transform([](const T& value) { return reinterpret_cast<T2>(value); });
    }

    /**
     * @brief Replaces each element with op(element).
     * @param op The function
     * @return this vector
     */
    template <typename F> constexpr Vector& apply(F&& op) {
        for (T& value : values) {
            value = std::invoke(op, value);
        }
        return *this;
    }

    /**
     * @brief Replaces each element with op(element, other element).
     * @param other Second operands
     * @param op The function
     * @return this vector
     */
    template <typename F> constexpr Vector& apply(const Vector& other, F&& op) {
        for (std::size_t i = 0; i < N; ++i) {
            values[i] = std::invoke(op, values[i], other.values[i]);
        }
        return *this;
    }

    /**
     * @brief Like apply, on a copy.
     * @param op The function
     * @return the modified copy
     */
    template <typename F> constexpr Vector applyToCopy(F&& op) const {
        Vector copy = *this;
        copy.apply(std::forward<F>(op));
        return copy;
    }

    /**
     * @brief Like apply, on a copy.
     * @param other Second operands
     * @param op The function
     * @return the modified copy
     */
    template <typename F> constexpr Vector applyToCopy(const Vector& other, F&& op) const {
        Vector copy = *this;
        copy.apply(other, std::forward<F>(op));
        return copy;
    }

    /**
     * @brief Sets every element.
     * @param value The value
     */
    constexpr void fill(const T& value) { values.fill(value); }

    /**
     * @brief Exchanges elements with another vector.
     * @param other The other vector
     */
    constexpr void swap(Vector& other) noexcept(std::is_nothrow_swappable_v<T>) { values.swap(other.values); }

    /**
     * @brief As std::array::begin.
     * @return the iterator
     */
    [[nodiscard]] constexpr iterator begin() noexcept { return values.begin(); }

    /**
     * @brief As std::array::begin.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_iterator begin() const noexcept { return values.begin(); }

    /**
     * @brief As std::array::cbegin.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return values.cbegin(); }

    /**
     * @brief As std::array::end.
     * @return the iterator
     */
    [[nodiscard]] constexpr iterator end() noexcept { return values.end(); }

    /**
     * @brief As std::array::end.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_iterator end() const noexcept { return values.end(); }

    /**
     * @brief As std::array::cend.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_iterator cend() const noexcept { return values.cend(); }

    /**
     * @brief As std::array::rbegin.
     * @return the iterator
     */
    [[nodiscard]] constexpr reverse_iterator rbegin() noexcept { return values.rbegin(); }

    /**
     * @brief As std::array::rbegin.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept { return values.rbegin(); }

    /**
     * @brief As std::array::crbegin.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept { return values.crbegin(); }

    /**
     * @brief As std::array::rend.
     * @return the iterator
     */
    [[nodiscard]] constexpr reverse_iterator rend() noexcept { return values.rend(); }

    /**
     * @brief As std::array::rend.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept { return values.rend(); }

    /**
     * @brief As std::array::crend.
     * @return the iterator
     */
    [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept { return values.crend(); }

    /**
     * @brief Number of elements.
     * @return N
     */
    [[nodiscard]] constexpr size_type size() const noexcept { return N; }

    /**
     * @brief Largest number of elements.
     * @return N
     */
    [[nodiscard]] constexpr size_type max_size() const noexcept { return N; }

    /**
     * @brief Checks for no elements.
     * @return true if N is 0
     */
    [[nodiscard]] constexpr bool empty() const noexcept { return N == 0; }

    /**
     * @brief Element by index, checked.
     * @details Throws std::out_of_range if index is not below N.
     * @param index The index
     * @return the element
     */
    [[nodiscard]] constexpr reference at(size_type index) { return values.at(index); }

    /**
     * @brief Element by index, unchecked.
     * @param index Below N
     * @return the element
     */
    [[nodiscard]] constexpr reference operator[](size_type index) noexcept { return values[index]; }

    /**
     * @brief First element.
     * @return the element
     */
    [[nodiscard]] constexpr reference front() noexcept { return values.front(); }

    /**
     * @brief Last element.
     * @return the element
     */
    [[nodiscard]] constexpr reference back() noexcept { return values.back(); }

    /**
     * @brief Element by index, checked.
     * @details Throws std::out_of_range if index is not below N.
     * @param index The index
     * @return the element
     */
    [[nodiscard]] constexpr const_reference at(size_type index) const { return values.at(index); }

    /**
     * @brief Element by index, unchecked.
     * @param index Below N
     * @return the element
     */
    [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept { return values[index]; }

    /**
     * @brief First element.
     * @return the element
     */
    [[nodiscard]] constexpr const_reference front() const noexcept { return values.front(); }

    /**
     * @brief Last element.
     * @return the element
     */
    [[nodiscard]] constexpr const_reference back() const noexcept { return values.back(); }

    /**
     * @brief The underlying array.
     * @return pointer to the first element
     */
    [[nodiscard]] constexpr pointer data() noexcept { return values.data(); }

    /**
     * @brief The underlying array.
     * @return pointer to the first element
     */
    [[nodiscard]] constexpr const_pointer data() const noexcept { return values.data(); }

    /**
     * @brief Compares all elements exactly.
     * @details Only available when T has operator==.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return true if all are equal
     */
    template <typename = void>
        requires requires(const T& value) {
            { value == value } -> BooleanTestable;
        }
    friend constexpr bool operator==(const Vector& lhs, const Vector& rhs) {
        for (std::size_t i = 0; i < N; ++i) {
            if (!(lhs.values[i] == rhs.values[i])) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Element-wise sum of two vectors.
     * @details Only available when HasPlus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the sum
     */
    template <typename = void>
        requires HasPlus<T>
    friend constexpr Vector operator+(const Vector& lhs, const Vector& rhs) {
        return lhs.applyToCopy(rhs, std::plus<>());
    }

    /**
     * @brief Element-wise sum of a vector and a scalar.
     * @details Only available when HasPlus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the sum
     */
    template <typename = void>
        requires HasPlus<T>
    friend constexpr Vector operator+(const Vector& lhs, const T& rhs) {
        return lhs.applyToCopy(Vector(rhs), std::plus<>());
    }

    /**
     * @brief Element-wise sum of a scalar and a vector.
     * @details Only available when HasPlus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the sum
     */
    template <typename = void>
        requires HasPlus<T>
    friend constexpr Vector operator+(const T& lhs, const Vector& rhs) {
        return Vector(lhs).apply(rhs, std::plus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise sum with a vector.
     * @details Only available when HasPlus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasPlus<T>
    friend constexpr Vector& operator+=(Vector& lhs, const Vector& rhs) {
        return lhs.apply(rhs, std::plus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise sum with a scalar.
     * @details Only available when HasPlus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasPlus<T>
    friend constexpr Vector& operator+=(Vector& lhs, const T& rhs) {
        return lhs.apply(Vector(rhs), std::plus<>());
    }

    /**
     * @brief Element-wise difference of two vectors.
     * @details Only available when HasMinus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the difference
     */
    template <typename = void>
        requires HasMinus<T>
    friend constexpr Vector operator-(const Vector& lhs, const Vector& rhs) {
        return lhs.applyToCopy(rhs, std::minus<>());
    }

    /**
     * @brief Element-wise difference of a vector and a scalar.
     * @details Only available when HasMinus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the difference
     */
    template <typename = void>
        requires HasMinus<T>
    friend constexpr Vector operator-(const Vector& lhs, const T& rhs) {
        return lhs.applyToCopy(Vector(rhs), std::minus<>());
    }

    /**
     * @brief Element-wise difference of a scalar and a vector.
     * @details Only available when HasMinus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the difference
     */
    template <typename = void>
        requires HasMinus<T>
    friend constexpr Vector operator-(const T& lhs, const Vector& rhs) {
        return Vector(lhs).apply(rhs, std::minus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise difference with a vector.
     * @details Only available when HasMinus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasMinus<T>
    friend constexpr Vector& operator-=(Vector& lhs, const Vector& rhs) {
        return lhs.apply(rhs, std::minus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise difference with a scalar.
     * @details Only available when HasMinus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasMinus<T>
    friend constexpr Vector& operator-=(Vector& lhs, const T& rhs) {
        return lhs.apply(Vector(rhs), std::minus<>());
    }

    /**
     * @brief Element-wise product of two vectors.
     * @details Only available when HasMultiplies<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the product
     */
    template <typename = void>
        requires HasMultiplies<T>
    friend constexpr Vector operator*(const Vector& lhs, const Vector& rhs) {
        return lhs.applyToCopy(rhs, detail::Multiplies{});
    }

    /**
     * @brief Element-wise product of a vector and a scalar.
     * @details Only available when HasMultiplies<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the product
     */
    template <typename = void>
        requires HasMultiplies<T>
    friend constexpr Vector operator*(const Vector& lhs, const T& rhs) {
        return lhs.applyToCopy(Vector(rhs), detail::Multiplies{});
    }

    /**
     * @brief Element-wise product of a scalar and a vector.
     * @details Only available when HasMultiplies<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the product
     */
    template <typename = void>
        requires HasMultiplies<T>
    friend constexpr Vector operator*(const T& lhs, const Vector& rhs) {
        return Vector(lhs).apply(rhs, detail::Multiplies{});
    }

    /**
     * @brief Replaces lhs with its element-wise product with a vector.
     * @details Only available when HasMultiplies<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasMultiplies<T>
    friend constexpr Vector& operator*=(Vector& lhs, const Vector& rhs) {
        return lhs.apply(rhs, detail::Multiplies{});
    }

    /**
     * @brief Replaces lhs with its element-wise product with a scalar.
     * @details Only available when HasMultiplies<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     */
    template <typename = void>
        requires HasMultiplies<T>
    friend constexpr Vector& operator*=(Vector& lhs, const T& rhs) {
        return lhs.apply(Vector(rhs), detail::Multiplies{});
    }

    /**
     * @brief Element-wise quotient of two vectors.
     * @details Only available when HasDivides<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the quotient
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasDivides<T>
    friend constexpr Vector operator/(const Vector& lhs, const Vector& rhs) {
        return lhs.applyToCopy(rhs, std::divides<>());
    }

    /**
     * @brief Element-wise quotient of a vector and a scalar.
     * @details Only available when HasDivides<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the quotient
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasDivides<T>
    friend constexpr Vector operator/(const Vector& lhs, const T& rhs) {
        return lhs.applyToCopy(Vector(rhs), std::divides<>());
    }

    /**
     * @brief Element-wise quotient of a scalar and a vector.
     * @details Only available when HasDivides<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the quotient
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasDivides<T>
    friend constexpr Vector operator/(const T& lhs, const Vector& rhs) {
        return Vector(lhs).apply(rhs, std::divides<>());
    }

    /**
     * @brief Replaces lhs with its element-wise quotient with a vector.
     * @details Only available when HasDivides<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasDivides<T>
    friend constexpr Vector& operator/=(Vector& lhs, const Vector& rhs) {
        return lhs.apply(rhs, std::divides<>());
    }

    /**
     * @brief Replaces lhs with its element-wise quotient with a scalar.
     * @details Only available when HasDivides<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasDivides<T>
    friend constexpr Vector& operator/=(Vector& lhs, const T& rhs) {
        return lhs.apply(Vector(rhs), std::divides<>());
    }

    /**
     * @brief Element-wise remainder of two vectors.
     * @details Only available when HasModulus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the remainder
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasModulus<T>
    friend constexpr Vector operator%(const Vector& lhs, const Vector& rhs) {
        return lhs.applyToCopy(rhs, std::modulus<>());
    }

    /**
     * @brief Element-wise remainder of a vector and a scalar.
     * @details Only available when HasModulus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the remainder
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasModulus<T>
    friend constexpr Vector operator%(const Vector& lhs, const T& rhs) {
        return lhs.applyToCopy(Vector(rhs), std::modulus<>());
    }

    /**
     * @brief Element-wise remainder of a scalar and a vector.
     * @details Only available when HasModulus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the remainder
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasModulus<T>
    friend constexpr Vector operator%(const T& lhs, const Vector& rhs) {
        return Vector(lhs).apply(rhs, std::modulus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise remainder with a vector.
     * @details Only available when HasModulus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasModulus<T>
    friend constexpr Vector& operator%=(Vector& lhs, const Vector& rhs) {
        return lhs.apply(rhs, std::modulus<>());
    }

    /**
     * @brief Replaces lhs with its element-wise remainder with a scalar.
     * @details Only available when HasModulus<T>.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return lhs
     * @attention Integral division by zero is undefined behaviour.
     */
    template <typename = void>
        requires HasModulus<T>
    friend constexpr Vector& operator%=(Vector& lhs, const T& rhs) {
        return lhs.apply(Vector(rhs), std::modulus<>());
    }

    /**
     * @brief Negates each element.
     * @details Only available when HasNegation<T>.
     * @param value The vector
     * @return the negated vector
     */
    template <typename = void>
        requires HasNegation<T>
    friend constexpr Vector operator-(const Vector& value) {
        return value.applyToCopy(std::negate<>());
    }

    /**
     * @brief Unary plus.
     * @param value The vector
     * @return a copy
     */
    friend constexpr Vector operator+(const Vector& value) { return value; }

  private:
    TStorage values{};
};

/**
 * @brief The point closest to point on the segment from a to b.
 * @details If the squared length of the segment is at most 1e-9, a is returned.
 * @param point The point
 * @param a Start of the segment
 * @param b End of the segment
 * @return the closest point
 * @attention Despite the name the line is a segment: the result never lies beyond a or b.
 */
template <typename T, std::size_t N>
    requires(N >= 1 && std::floating_point<T>)
constexpr Vector<T, N> closestPointOnLine(const Vector<T, N>& point, const Vector<T, N>& a, const Vector<T, N>& b) {
    const Vector<T, N> segment = b - a;
    const T lengthSquared = segment.lengthSquared();
    if (lengthSquared <= static_cast<T>(1e-9)) {
        return a;
    }
    const T length = math::sqrt(lengthSquared);
    const Vector<T, N> direction = segment / length;
    const T distance = direction.dot(point - a);
    if (distance <= 0) {
        return a;
    }
    if (distance >= length) {
        return b;
    }
    return a + direction * distance;
}

/**
 * @brief Checks whether a point is within a radius of a center.
 * @param point The point
 * @param center The center
 * @param radius The radius
 * @return true if the distance rounded to nearest is at most radius
 * @attention Rounding includes points up to half a unit outside the radius. For N = 3 this is a sphere.
 * @attention Usable in constant expressions only where std::round is.
 */
template <typename T, std::size_t N>
    requires(N >= 1 && std::floating_point<T>)
constexpr bool isInsideCircle(const Vector<T, N>& point, const Vector<T, N>& center, std::int32_t radius) {
    return std::round((center - point).length()) <= radius;
}

/**
 * @brief Element I, for structured bindings.
 * @param vector The vector
 * @return the element
 */
template <std::size_t I, typename T, std::size_t N>
    requires(I < N)
constexpr T& get(Vector<T, N>& vector) noexcept {
    return vector[I];
}

/**
 * @brief Element I, for structured bindings.
 * @param vector The vector
 * @return the element
 */
template <std::size_t I, typename T, std::size_t N>
    requires(I < N)
constexpr const T& get(const Vector<T, N>& vector) noexcept {
    return vector[I];
}

/**
 * @brief Element I, for structured bindings.
 * @param vector The vector
 * @return the element
 */
template <std::size_t I, typename T, std::size_t N>
    requires(I < N)
constexpr T&& get(Vector<T, N>&& vector) noexcept {
    return std::move(vector[I]);
}

} // namespace math

#undef CPPUTILS_MAY_ALIAS

#ifdef _LIBCPP_BEGIN_NAMESPACE_STD
_LIBCPP_BEGIN_NAMESPACE_STD
#else
namespace std {
#endif

/**
 * @brief Gives std::span over a Vector the fixed extent N.
 */
template <class T, size_t N> span(math::Vector<T, N>&) -> span<T, N>;

/**
 * @brief Gives std::span over a const Vector the fixed extent N.
 */
template <class T, size_t N> span(const math::Vector<T, N>&) -> span<const T, N>;

#ifdef _LIBCPP_END_NAMESPACE_STD
_LIBCPP_END_NAMESPACE_STD
#else
} // namespace std
#endif

namespace std {

/**
 * @brief Makes Vector usable in structured bindings.
 */
template <typename T, size_t N> struct tuple_size<math::Vector<T, N>> : integral_constant<size_t, N> {};

/** @brief Gives every element of a Vector the type T, for structured bindings. */
template <size_t I, typename T, size_t N> struct tuple_element<I, math::Vector<T, N>> {
    using type = T;
};

/**
 * @brief Numeric limits of a Vector: every element holds the corresponding limit of T.
 * @attention Does not have the members has_denorm and has_denorm_loss.
 */
template <typename T, size_t N>
    requires numeric_limits<T>::is_specialized
class numeric_limits<math::Vector<T, N>> {
  public:
    /** @brief Same as for T. */
    static constexpr bool is_specialized = numeric_limits<T>::is_specialized;
    /** @brief Same as for T. */
    static constexpr bool is_signed = numeric_limits<T>::is_signed;
    /** @brief Same as for T. */
    static constexpr bool is_integer = numeric_limits<T>::is_integer;
    /** @brief Same as for T. */
    static constexpr bool is_exact = numeric_limits<T>::is_exact;
    /** @brief Same as for T. */
    static constexpr bool has_infinity = numeric_limits<T>::has_infinity;
    /** @brief Same as for T. */
    static constexpr bool has_quiet_NaN = numeric_limits<T>::has_quiet_NaN;
    /** @brief Same as for T. */
    static constexpr bool has_signaling_NaN = numeric_limits<T>::has_signaling_NaN;
    /** @brief Same as for T. */
    static constexpr bool is_iec559 = numeric_limits<T>::is_iec559;
    /** @brief Same as for T. */
    static constexpr bool is_bounded = numeric_limits<T>::is_bounded;
    /** @brief Same as for T. */
    static constexpr bool is_modulo = numeric_limits<T>::is_modulo;
    /** @brief Same as for T. */
    static constexpr bool traps = numeric_limits<T>::traps;
    /** @brief Same as for T. */
    static constexpr bool tinyness_before = numeric_limits<T>::tinyness_before;
    /** @brief Same as for T. */
    static constexpr float_round_style round_style = numeric_limits<T>::round_style;
    /** @brief Same as for T. */
    static constexpr int digits = numeric_limits<T>::digits;
    /** @brief Same as for T. */
    static constexpr int digits10 = numeric_limits<T>::digits10;
    /** @brief Same as for T. */
    static constexpr int max_digits10 = numeric_limits<T>::max_digits10;
    /** @brief Same as for T. */
    static constexpr int radix = numeric_limits<T>::radix;
    /** @brief Same as for T. */
    static constexpr int min_exponent = numeric_limits<T>::min_exponent;
    /** @brief Same as for T. */
    static constexpr int min_exponent10 = numeric_limits<T>::min_exponent10;
    /** @brief Same as for T. */
    static constexpr int max_exponent = numeric_limits<T>::max_exponent;
    /** @brief Same as for T. */
    static constexpr int max_exponent10 = numeric_limits<T>::max_exponent10;

    /**
     * @brief Vector of numeric_limits<T>::min().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N>(min)() noexcept {
        return math::Vector<T, N>((numeric_limits<T>::min)());
    }

    /**
     * @brief Vector of numeric_limits<T>::max().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N>(max)() noexcept {
        return math::Vector<T, N>((numeric_limits<T>::max)());
    }

    /**
     * @brief Vector of numeric_limits<T>::lowest().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> lowest() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::lowest());
    }

    /**
     * @brief Vector of numeric_limits<T>::epsilon().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> epsilon() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::epsilon());
    }

    /**
     * @brief Vector of numeric_limits<T>::round_error().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> round_error() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::round_error());
    }

    /**
     * @brief Vector of numeric_limits<T>::denorm_min().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> denorm_min() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::denorm_min());
    }

    /**
     * @brief Vector of numeric_limits<T>::infinity().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> infinity() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::infinity());
    }

    /**
     * @brief Vector of numeric_limits<T>::quiet_NaN().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> quiet_NaN() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::quiet_NaN());
    }

    /**
     * @brief Vector of numeric_limits<T>::signaling_NaN().
     * @return the vector
     */
    [[nodiscard]] static constexpr math::Vector<T, N> signaling_NaN() noexcept {
        return math::Vector<T, N>(numeric_limits<T>::signaling_NaN());
    }
};

} // namespace std
