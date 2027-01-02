#pragma once

#include "enum_limits.h"

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>

namespace enums {

namespace detail {

/**
 * @brief The invalid value of an EnumOptional that is not given one.
 * @details EnumLimits<E>::first - 1 converted to the underlying type. Rejected at compile time if within the limits.
 */
template <typename E> struct DefaultInvalidValue {
    /** @brief One below the range of E, after conversion to the underlying type. */
    static constexpr E value = static_cast<E>(static_cast<std::underlying_type_t<E>>(EnumLimits<E>::first - 1));
    static_assert(static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(value)) < EnumLimits<E>::first ||
                      static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(value)) >= EnumLimits<E>::end,
                  "The default invalid value lies within EnumLimits, pass InvalidValue explicitly");
};

/** @brief False for types that are not a std::optional. */
template <typename T> inline constexpr bool isStdOptionalV = false;

/** @brief True for every std::optional. */
template <typename T> inline constexpr bool isStdOptionalV<std::optional<T>> = true;

} // namespace detail

/**
 * @brief An optional enum stored in one enum value, using InvalidValue to mean empty.
 * @details Mirrors std::optional. InvalidValue defaults to EnumLimits<E>::first - 1 converted to the underlying
 * type. A defaulted value that ends up inside the limits is rejected at compile time; an explicit one is allowed
 * anywhere.
 * @attention Storing InvalidValue by any route, including writing through operator* or value(), makes the
 * optional empty.
 * @attention operator* on an empty optional is well defined and returns InvalidValue.
 * @attention For an enum without a fixed underlying type the default must be within the enum's value range. If the
 * limits start at 0 it is not, and compilers may reject it.
 * @attention The converting move constructor and assignment empty the source, unlike std::optional. Moving
 * between identical types leaves the source unchanged.
 */
template <typename E, E InvalidValue = detail::DefaultInvalidValue<E>::value>
    requires std::is_enum_v<E>
class EnumOptional;

/**
 * @brief Detects specialisations of EnumOptional.
 */
template <typename T> struct IsEnumOptional : std::false_type {};

/** @brief Marks every EnumOptional. */
template <typename E, E InvalidValue> struct IsEnumOptional<EnumOptional<E, InvalidValue>> : std::true_type {};

/**
 * @brief True if T, ignoring cv and reference, is an EnumOptional.
 */
template <typename T> inline constexpr bool isEnumOptionalV = IsEnumOptional<std::remove_cvref_t<T>>::value;

template <typename E, E InvalidValue>
    requires std::is_enum_v<E>
class EnumOptional {
  public:
    using value_type = E;

    /**
     * @brief Creates an empty optional.
     */
    constexpr EnumOptional() noexcept = default;

    /**
     * @brief Creates an empty optional.
     * @param none std::nullopt
     */
    constexpr EnumOptional([[maybe_unused]] std::nullopt_t none) noexcept {}

    /**
     * @brief Copies an optional.
     * @param other The source
     */
    constexpr EnumOptional(const EnumOptional& other) noexcept = default;

    /**
     * @brief Copies an optional.
     * @param other The source, left unchanged
     */
    constexpr EnumOptional(EnumOptional&& other) noexcept = default;

    /**
     * @brief Holds a value.
     * @param value The value; InvalidValue gives an empty optional
     * @attention Explicit when the source type does not convert implicitly to E, as for a type with an explicit
     * conversion operator.
     */
    template <typename U = E>
        requires std::constructible_from<E, U&&> && (!isEnumOptionalV<U>)
    explicit(!std::convertible_to<U&&, E>) constexpr EnumOptional(U&& value) noexcept(
        std::is_nothrow_constructible_v<E, U&&>)
        : value_(std::forward<U>(value)) {}

    /**
     * @brief Converts from an optional with another type or invalid value.
     * @details Empty if other is empty, or if its value converts to InvalidValue.
     * @param other The source
     * @attention Explicit when the source type does not convert implicitly to E, as for a type with an explicit
     * conversion operator.
     */
    template <typename U, U OtherInvalid>
        requires std::constructible_from<E, const U&>
    explicit(!std::convertible_to<const U&, E>) constexpr EnumOptional(
        const EnumOptional<U, OtherInvalid>& other) noexcept(std::is_nothrow_constructible_v<E, const U&>)
        : value_(other ? static_cast<E>(*other) : InvalidValue) {}

    /**
     * @brief Converts from another optional and empties it.
     * @param other The source
     * @attention other is reset.
     * @attention Explicit when the source type does not convert implicitly to E, as for a type with an explicit
     * conversion operator.
     */
    template <typename U, U OtherInvalid>
        requires std::constructible_from<E, U&&>
    explicit(!std::convertible_to<U&&, E>) constexpr EnumOptional(EnumOptional<U, OtherInvalid>&& other) noexcept(
        std::is_nothrow_constructible_v<E, U&&>)
        : value_(other ? static_cast<E>(*std::move(other)) : InvalidValue) {
        other.reset();
    }

    /**
     * @brief Converts from std::optional.
     * @param other The source
     * @attention Explicit when the source type does not convert implicitly to E, as for a type with an explicit
     * conversion operator.
     */
    template <typename U>
        requires std::constructible_from<E, const U&>
    explicit(!std::convertible_to<const U&, E>) constexpr EnumOptional(const std::optional<U>& other) noexcept(
        std::is_nothrow_constructible_v<E, const U&>)
        : value_(other ? static_cast<E>(*other) : InvalidValue) {}

    /**
     * @brief Converts from std::optional and resets it.
     * @param other The source
     * @attention other is reset.
     * @attention Explicit when the source type does not convert implicitly to E, as for a type with an explicit
     * conversion operator.
     */
    template <typename U>
        requires std::constructible_from<E, U&&>
    explicit(!std::convertible_to<U&&, E>) constexpr EnumOptional(std::optional<U>&& other) noexcept(
        std::is_nothrow_constructible_v<E, U&&>)
        : value_(other ? static_cast<E>(*std::move(other)) : InvalidValue) {
        other.reset();
    }

    /**
     * @brief Constructs the value in place.
     * @param inPlace std::in_place
     * @param args Arguments for the value
     */
    template <typename... Args>
        requires std::constructible_from<E, Args&&...>
    constexpr explicit EnumOptional([[maybe_unused]] std::in_place_t inPlace,
                                    Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args&&...>)
        : value_(std::forward<Args>(args)...) {}

    /**
     * @brief Empties the optional.
     * @param none std::nullopt
     * @return this optional
     */
    constexpr EnumOptional& operator=([[maybe_unused]] std::nullopt_t none) noexcept {
        reset();
        return *this;
    }

    /**
     * @brief Copies an optional.
     * @param other The source
     * @return this optional
     */
    constexpr EnumOptional& operator=(const EnumOptional& other) noexcept = default;

    /**
     * @brief Copies an optional.
     * @param other The source, left unchanged
     * @return this optional
     */
    constexpr EnumOptional& operator=(EnumOptional&& other) noexcept = default;

    /**
     * @brief Stores a value.
     * @param value The value; InvalidValue empties the optional
     * @return this optional
     * @attention `= {}` empties the optional, as for std::optional.
     */
    template <typename U>
        requires std::constructible_from<E, U&&> && std::assignable_from<E&, U&&> && (!isEnumOptionalV<U>)
    constexpr EnumOptional& operator=(U&& value) noexcept(std::is_nothrow_assignable_v<E&, U&&>) {
        value_ = std::forward<U>(value);
        return *this;
    }

    /**
     * @brief Assigns from an optional with another type or invalid value.
     * @param other The source
     * @return this optional
     */
    template <typename U, U OtherInvalid>
        requires std::constructible_from<E, const U&> && std::assignable_from<E&, const U&>
    constexpr EnumOptional&
    operator=(const EnumOptional<U, OtherInvalid>& other) noexcept(std::is_nothrow_constructible_v<E, const U&>) {
        value_ = other ? static_cast<E>(*other) : InvalidValue;
        return *this;
    }

    /**
     * @brief Assigns from another optional and empties it.
     * @param other The source
     * @return this optional
     * @attention other is reset.
     */
    template <typename U, U OtherInvalid>
        requires std::constructible_from<E, U&&> && std::assignable_from<E&, U&&>
    constexpr EnumOptional&
    operator=(EnumOptional<U, OtherInvalid>&& other) noexcept(std::is_nothrow_constructible_v<E, U&&>) {
        value_ = other ? static_cast<E>(*std::move(other)) : InvalidValue;
        other.reset();
        return *this;
    }

    /**
     * @brief Assigns from std::optional.
     * @param other The source
     * @return this optional
     */
    template <typename U>
        requires std::constructible_from<E, const U&> && std::assignable_from<E&, const U&>
    constexpr EnumOptional&
    operator=(const std::optional<U>& other) noexcept(std::is_nothrow_constructible_v<E, const U&>) {
        value_ = other ? static_cast<E>(*other) : InvalidValue;
        return *this;
    }

    /**
     * @brief Assigns from std::optional and resets it.
     * @param other The source
     * @return this optional
     * @attention other is reset.
     */
    template <typename U>
        requires std::constructible_from<E, U&&> && std::assignable_from<E&, U&&>
    constexpr EnumOptional& operator=(std::optional<U>&& other) noexcept(std::is_nothrow_constructible_v<E, U&&>) {
        value_ = other ? static_cast<E>(*std::move(other)) : InvalidValue;
        other.reset();
        return *this;
    }

    /**
     * @brief Accesses the stored value.
     * @return pointer to the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr const E* operator->() const noexcept { return &value_; }

    /**
     * @brief Accesses the stored value.
     * @return pointer to the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr E* operator->() noexcept { return &value_; }

    /**
     * @brief Accesses the stored value without checking.
     * @return the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr const E& operator*() const& noexcept { return value_; }

    /**
     * @brief Accesses the stored value without checking.
     * @return the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr E& operator*() & noexcept { return value_; }

    /**
     * @brief Accesses the stored value without checking.
     * @return the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr const E&& operator*() const&& noexcept { return std::move(value_); }

    /**
     * @brief Accesses the stored value without checking.
     * @return the stored value
     * @attention Defined even when empty, unlike std::optional.
     */
    constexpr E&& operator*() && noexcept { return std::move(value_); }

    /**
     * @brief Checks for a value.
     * @return true if not empty
     */
    constexpr explicit operator bool() const noexcept { return has_value(); }

    /**
     * @brief Checks for a value.
     * @return true if the stored value differs from InvalidValue
     */
    constexpr bool has_value() const noexcept { return value_ != InvalidValue; }

    /**
     * @brief Accesses the value, checking that there is one.
     * @details Throws std::bad_optional_access if empty.
     * @return the value
     */
    constexpr E& value() & {
        if (!has_value()) {
            throw std::bad_optional_access();
        }
        return value_;
    }

    /**
     * @brief Accesses the value, checking that there is one.
     * @details Throws std::bad_optional_access if empty.
     * @return the value
     */
    constexpr const E& value() const& {
        if (!has_value()) {
            throw std::bad_optional_access();
        }
        return value_;
    }

    /**
     * @brief Accesses the value, checking that there is one.
     * @details Throws std::bad_optional_access if empty.
     * @return the value
     */
    constexpr E&& value() && {
        if (!has_value()) {
            throw std::bad_optional_access();
        }
        return std::move(value_);
    }

    /**
     * @brief Accesses the value, checking that there is one.
     * @details Throws std::bad_optional_access if empty.
     * @return the value
     */
    constexpr const E&& value() const&& {
        if (!has_value()) {
            throw std::bad_optional_access();
        }
        return std::move(value_);
    }

    /**
     * @brief Returns the value, or a fallback if empty.
     * @param fallback Used if empty
     * @return the value or the fallback
     * @attention fallback is converted with static_cast, so an integer is accepted, unlike with std::optional.
     */
    template <typename U = E>
    constexpr E value_or(U&& fallback) const& noexcept(noexcept(static_cast<E>(std::forward<U>(fallback)))) {
        return has_value() ? value_ : static_cast<E>(std::forward<U>(fallback));
    }

    /**
     * @brief Returns the value, or a fallback if empty.
     * @param fallback Used if empty
     * @return the value or the fallback
     * @attention fallback is converted with static_cast, so an integer is accepted, unlike with std::optional.
     */
    template <typename U = E>
    constexpr E value_or(U&& fallback) && noexcept(noexcept(static_cast<E>(std::forward<U>(fallback)))) {
        return has_value() ? value_ : static_cast<E>(std::forward<U>(fallback));
    }

    /**
     * @brief Applies a function returning an optional to the value.
     * @param f Called with the value if there is one
     * @return the result of f, or a value-initialised result if empty
     */
    template <typename F> constexpr auto and_then(F&& f) & {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, E&>>;
        if (has_value()) {
            return Result(std::invoke(std::forward<F>(f), value_));
        }
        return Result();
    }

    /**
     * @brief Applies a function returning an optional to the value.
     * @param f Called with the value if there is one
     * @return the result of f, or a value-initialised result if empty
     */
    template <typename F> constexpr auto and_then(F&& f) const& {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, const E&>>;
        if (has_value()) {
            return Result(std::invoke(std::forward<F>(f), value_));
        }
        return Result();
    }

    /**
     * @brief Applies a function returning an optional to the value.
     * @param f Called with the value if there is one
     * @return the result of f, or a value-initialised result if empty
     */
    template <typename F> constexpr auto and_then(F&& f) && {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, E>>;
        if (has_value()) {
            return Result(std::invoke(std::forward<F>(f), std::move(value_)));
        }
        return Result();
    }

    /**
     * @brief Applies a function returning an optional to the value.
     * @param f Called with the value if there is one
     * @return the result of f, or a value-initialised result if empty
     */
    template <typename F> constexpr auto and_then(F&& f) const&& {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, const E>>;
        if (has_value()) {
            return Result(std::invoke(std::forward<F>(f), std::move(value_)));
        }
        return Result();
    }

    /**
     * @brief Maps the value through a function.
     * @param f Called with the value if there is one
     * @return the result of f, or std::nullopt if empty
     * @attention Returns std::optional, not EnumOptional.
     */
    template <typename F> constexpr std::optional<std::remove_cv_t<std::invoke_result_t<F, E&>>> transform(F&& f) & {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), value_);
        }
        return std::nullopt;
    }

    /**
     * @brief Maps the value through a function.
     * @param f Called with the value if there is one
     * @return the result of f, or std::nullopt if empty
     * @attention Returns std::optional, not EnumOptional.
     */
    template <typename F>
    constexpr std::optional<std::remove_cv_t<std::invoke_result_t<F, const E&>>> transform(F&& f) const& {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), value_);
        }
        return std::nullopt;
    }

    /**
     * @brief Maps the value through a function.
     * @param f Called with the value if there is one
     * @return the result of f, or std::nullopt if empty
     * @attention Returns std::optional, not EnumOptional.
     */
    template <typename F> constexpr std::optional<std::remove_cv_t<std::invoke_result_t<F, E>>> transform(F&& f) && {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), std::move(value_));
        }
        return std::nullopt;
    }

    /**
     * @brief Maps the value through a function.
     * @param f Called with the value if there is one
     * @return the result of f, or std::nullopt if empty
     * @attention Returns std::optional, not EnumOptional.
     */
    template <typename F>
    constexpr std::optional<std::remove_cv_t<std::invoke_result_t<F, const E>>> transform(F&& f) const&& {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), std::move(value_));
        }
        return std::nullopt;
    }

    /**
     * @brief Returns this optional, or the result of a function if empty.
     * @param f Called without arguments if empty
     * @return this optional or the result of f
     */
    template <typename F> constexpr EnumOptional or_else(F&& f) const& {
        if (has_value()) {
            return *this;
        }
        return std::invoke(std::forward<F>(f));
    }

    /**
     * @brief Returns this optional, or the result of a function if empty.
     * @param f Called without arguments if empty
     * @return this optional or the result of f
     */
    template <typename F> constexpr EnumOptional or_else(F&& f) && {
        if (has_value()) {
            return std::move(*this);
        }
        return std::invoke(std::forward<F>(f));
    }

    /**
     * @brief Exchanges values with another optional.
     * @param other The other optional
     */
    constexpr void swap(EnumOptional& other) noexcept { std::swap(value_, other.value_); }

    /**
     * @brief Empties the optional.
     */
    constexpr void reset() noexcept { value_ = InvalidValue; }

    /**
     * @brief Constructs a new value.
     * @param args Arguments for the value
     * @return the stored value
     * @attention A single argument is cast to E, so an integer is accepted, unlike with std::optional. InvalidValue
     * leaves the optional empty.
     */
    template <typename... Args>
    constexpr E& emplace(Args&&... args) noexcept(noexcept(E(std::forward<Args>(args)...))) {
        value_ = E(std::forward<Args>(args)...);
        return value_;
    }

    /**
     * @brief Converts to std::optional.
     * @return the value, or std::nullopt if empty
     */
    constexpr std::optional<E> to_optional() const noexcept {
        return has_value() ? std::optional<E>(value_) : std::nullopt;
    }

    /**
     * @brief Converts to std::optional.
     * @return the same as to_optional()
     */
    constexpr operator std::optional<E>() const noexcept { return to_optional(); }

  private:
    E value_ = InvalidValue;
};

/**
 * @brief Deduces the enum type from a value.
 */
template <typename E> EnumOptional(E) -> EnumOptional<E>;

/**
 * @brief Compares two optionals.
 * @param lhs Left operand
 * @param rhs Right operand
 * @return true if both are empty, or both hold equal values
 */
template <typename T, T I, typename U, U J>
    requires requires(const T& t, const U& u) {
        { t == u } -> std::convertible_to<bool>;
    }
constexpr bool operator==(const EnumOptional<T, I>& lhs,
                          const EnumOptional<U, J>& rhs) noexcept(noexcept(static_cast<bool>(*lhs == *rhs)));

/**
 * @brief Orders two optionals, empty before any value.
 * @param lhs Left operand
 * @param rhs Right operand
 * @return the ordering
 */
template <typename T, T I, typename U, U J>
    requires std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U>
operator<=>(const EnumOptional<T, I>& lhs, const EnumOptional<U, J>& rhs) noexcept(noexcept(*lhs <=> *rhs));

/**
 * @brief Checks for emptiness.
 * @param opt The optional
 * @param none std::nullopt
 * @return true if empty
 */
template <typename T, T I> constexpr bool operator==(const EnumOptional<T, I>& opt, std::nullopt_t none) noexcept;

/**
 * @brief Orders an optional against std::nullopt.
 * @param opt The optional
 * @param none std::nullopt
 * @return equal if empty, otherwise greater
 */
template <typename T, T I>
constexpr std::strong_ordering operator<=>(const EnumOptional<T, I>& opt, std::nullopt_t none) noexcept;

/**
 * @brief Compares with a std::optional.
 * @param opt The optional
 * @param other The std::optional
 * @return true if both are empty, or both hold equal values
 */
template <typename T, T I, typename U>
    requires std::equality_comparable_with<T, U>
constexpr bool operator==(const EnumOptional<T, I>& opt,
                          const std::optional<U>& other) noexcept(noexcept(static_cast<bool>(*opt == *other)));

/**
 * @brief Orders against a std::optional, empty before any value.
 * @param opt The optional
 * @param other The std::optional
 * @return the ordering
 */
template <typename T, T I, typename U>
    requires std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U>
operator<=>(const EnumOptional<T, I>& opt, const std::optional<U>& other) noexcept(noexcept(*opt <=> *other));

/**
 * @brief Compares with a plain value.
 * @param opt The optional
 * @param value The value
 * @return true if opt holds an equal value
 * @attention An empty optional equals no value, not even InvalidValue.
 */
template <typename T, T I, typename U>
    requires(!std::same_as<U, std::nullopt_t>) && (!isEnumOptionalV<U>) && (!detail::isStdOptionalV<U>) &&
            requires(const T& t, const U& u) {
                { t == u } -> std::convertible_to<bool>;
            }
constexpr bool operator==(const EnumOptional<T, I>& opt,
                          const U& value) noexcept(noexcept(static_cast<bool>(*opt == value)));

/**
 * @brief Orders against a plain value, empty before any value.
 * @param opt The optional
 * @param value The value
 * @return the ordering
 */
template <typename T, T I, typename U>
    requires(!std::same_as<U, std::nullopt_t>) && (!isEnumOptionalV<U>) && (!detail::isStdOptionalV<U>) &&
            std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U> operator<=>(const EnumOptional<T, I>& opt,
                                                            const U& value) noexcept(noexcept(*opt <=> value));

/**
 * @brief Exchanges two optionals.
 * @param lhs Left operand
 * @param rhs Right operand
 */
template <typename T, T I> constexpr void swap(EnumOptional<T, I>& lhs, EnumOptional<T, I>& rhs) noexcept;

/**
 * @brief Makes an optional holding a value.
 * @param value The value
 * @return the optional
 */
template <typename T> constexpr EnumOptional<std::decay_t<T>> makeEnumOptional(T&& value) noexcept;

/**
 * @brief Makes an optional with a value constructed in place.
 * @param args Arguments for the value
 * @return the optional
 */
template <typename E, typename... Args>
constexpr EnumOptional<E> makeEnumOptional(Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args&&...>);

template <typename T, T I, typename U, U J>
    requires requires(const T& t, const U& u) {
        { t == u } -> std::convertible_to<bool>;
    }
constexpr bool operator==(const EnumOptional<T, I>& lhs,
                          const EnumOptional<U, J>& rhs) noexcept(noexcept(static_cast<bool>(*lhs == *rhs))) {
    if (lhs.has_value() != rhs.has_value()) {
        return false;
    }
    return !lhs.has_value() || *lhs == *rhs;
}

template <typename T, T I, typename U, U J>
    requires std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U>
operator<=>(const EnumOptional<T, I>& lhs, const EnumOptional<U, J>& rhs) noexcept(noexcept(*lhs <=> *rhs)) {
    if (lhs.has_value() && rhs.has_value()) {
        return *lhs <=> *rhs;
    }
    return lhs.has_value() <=> rhs.has_value();
}

template <typename T, T I> constexpr bool operator==(const EnumOptional<T, I>& opt, std::nullopt_t) noexcept {
    return !opt.has_value();
}

template <typename T, T I>
constexpr std::strong_ordering operator<=>(const EnumOptional<T, I>& opt, std::nullopt_t) noexcept {
    return opt.has_value() <=> false;
}

template <typename T, T I, typename U>
    requires std::equality_comparable_with<T, U>
constexpr bool operator==(const EnumOptional<T, I>& opt,
                          const std::optional<U>& other) noexcept(noexcept(static_cast<bool>(*opt == *other))) {
    if (opt.has_value() != other.has_value()) {
        return false;
    }
    return !opt.has_value() || *opt == *other;
}

template <typename T, T I, typename U>
    requires std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U>
operator<=>(const EnumOptional<T, I>& opt, const std::optional<U>& other) noexcept(noexcept(*opt <=> *other)) {
    if (opt.has_value() && other.has_value()) {
        return *opt <=> *other;
    }
    return opt.has_value() <=> other.has_value();
}

template <typename T, T I, typename U>
    requires(!std::same_as<U, std::nullopt_t>) && (!isEnumOptionalV<U>) && (!detail::isStdOptionalV<U>) &&
            requires(const T& t, const U& u) {
                { t == u } -> std::convertible_to<bool>;
            }
constexpr bool operator==(const EnumOptional<T, I>& opt,
                          const U& value) noexcept(noexcept(static_cast<bool>(*opt == value))) {
    return opt.has_value() && *opt == value;
}

template <typename T, T I, typename U>
    requires(!std::same_as<U, std::nullopt_t>) && (!isEnumOptionalV<U>) && (!detail::isStdOptionalV<U>) &&
            std::three_way_comparable_with<T, U>
constexpr std::compare_three_way_result_t<T, U> operator<=>(const EnumOptional<T, I>& opt,
                                                            const U& value) noexcept(noexcept(*opt <=> value)) {
    if (opt.has_value()) {
        return *opt <=> value;
    }
    return std::strong_ordering::less;
}

template <typename T, T I> constexpr void swap(EnumOptional<T, I>& lhs, EnumOptional<T, I>& rhs) noexcept {
    lhs.swap(rhs);
}

template <typename T> constexpr EnumOptional<std::decay_t<T>> makeEnumOptional(T&& value) noexcept {
    return EnumOptional<std::decay_t<T>>(std::forward<T>(value));
}

template <typename E, typename... Args>
constexpr EnumOptional<E> makeEnumOptional(Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args&&...>) {
    return EnumOptional<E>(std::in_place, std::forward<Args>(args)...);
}

} // namespace enums

namespace std {

/**
 * @brief Hashes an EnumOptional by its stored value.
 * @details An empty optional hashes as InvalidValue. Equal optionals of one type hash equally.
 * @attention Optionals of different types or invalid values may compare equal yet hash differently.
 */
template <typename E, E InvalidValue> struct hash<enums::EnumOptional<E, InvalidValue>> {
    /**
     * @brief Computes the hash.
     * @param opt The optional
     * @return the hash
     */
    size_t operator()(const enums::EnumOptional<E, InvalidValue>& opt) const noexcept { return hash<E>{}(*opt); }
};

} // namespace std
