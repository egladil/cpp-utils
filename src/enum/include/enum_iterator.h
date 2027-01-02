#pragma once

#include "enum_limits.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <type_traits>

namespace enums {

/**
 * @brief Random access iterator over consecutive integer values of an enum.
 * @details The position is held as a std::intmax_t, so the past-the-end position need not be representable by the enum.
 * Dereferencing returns the enum by value.
 * @attention Every integer value is visited, including values in gaps that have no enumerator.
 * @attention The legacy iterator_category is input_iterator_tag, since operator* does not return a reference.
 * @attention Values of an unsigned 64-bit enum above INT64_MAX wrap to negative positions, so a range up to one is
 * empty or wrong.
 */
template <typename E>
    requires std::is_enum_v<E>
class EnumIterator {
  public:
    using value_type = E;
    using underlying_type = std::underlying_type_t<E>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    /** @brief The enum value itself, not a reference. */
    using reference = E;
    /** @brief The enum value itself, not a reference. */
    using const_reference = E;
    using iterator_concept = std::random_access_iterator_tag;
    /** @brief Input only for legacy algorithms, since operator* returns by value. */
    using iterator_category = std::input_iterator_tag;

    /**
     * @brief Creates an iterator at position 0.
     */
    constexpr EnumIterator() noexcept = default;

    /**
     * @brief Creates an iterator pointing at a value.
     * @param value The value to point at
     */
    explicit constexpr EnumIterator(E value) noexcept
        : position_(static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(value))) {}

    /**
     * @brief Creates an iterator from an integer position, such as a past-the-end position.
     * @param position The integer value of the position
     * @return the iterator
     */
    static constexpr EnumIterator fromPosition(std::intmax_t position) noexcept {
        EnumIterator result;
        result.position_ = position;
        return result;
    }

    /**
     * @brief Reads the value at the iterator.
     * @return the enum value
     * @attention The position must be representable by E. A past-the-end iterator must not be dereferenced.
     */
    constexpr E operator*() const noexcept { return static_cast<E>(static_cast<std::underlying_type_t<E>>(position_)); }

    /**
     * @brief Reads the value at an offset from the iterator.
     * @param offset Number of steps from this iterator
     * @return the enum value
     */
    constexpr E operator[](difference_type offset) const noexcept { return *(*this + offset); }

    /**
     * @brief Steps forward.
     * @return this iterator
     */
    constexpr EnumIterator& operator++() noexcept {
        ++position_;
        return *this;
    }

    /**
     * @brief Steps forward.
     * @return the iterator before the step
     */
    constexpr EnumIterator operator++(int) noexcept {
        const EnumIterator result = *this;
        ++position_;
        return result;
    }

    /**
     * @brief Steps backward.
     * @return this iterator
     */
    constexpr EnumIterator& operator--() noexcept {
        --position_;
        return *this;
    }

    /**
     * @brief Steps backward.
     * @return the iterator before the step
     */
    constexpr EnumIterator operator--(int) noexcept {
        const EnumIterator result = *this;
        --position_;
        return result;
    }

    /**
     * @brief Moves forward by a number of steps.
     * @param offset Number of steps, may be negative
     * @return this iterator
     */
    constexpr EnumIterator& operator+=(difference_type offset) noexcept {
        position_ += offset;
        return *this;
    }

    /**
     * @brief Moves backward by a number of steps.
     * @param offset Number of steps, may be negative
     * @return this iterator
     */
    constexpr EnumIterator& operator-=(difference_type offset) noexcept {
        position_ -= offset;
        return *this;
    }

    /**
     * @brief Offsets an iterator forward.
     * @param it The iterator
     * @param offset Number of steps
     * @return the moved iterator
     */
    friend constexpr EnumIterator operator+(const EnumIterator& it, difference_type offset) noexcept {
        return fromPosition(it.position_ + offset);
    }

    /**
     * @brief Offsets an iterator forward.
     * @param offset Number of steps
     * @param it The iterator
     * @return the moved iterator
     */
    friend constexpr EnumIterator operator+(difference_type offset, const EnumIterator& it) noexcept {
        return fromPosition(it.position_ + offset);
    }

    /**
     * @brief Offsets an iterator backward.
     * @param it The iterator
     * @param offset Number of steps
     * @return the moved iterator
     */
    friend constexpr EnumIterator operator-(const EnumIterator& it, difference_type offset) noexcept {
        return fromPosition(it.position_ - offset);
    }

    /**
     * @brief Distance between two iterators.
     * @param lhs The end of the distance
     * @param rhs The start of the distance
     * @return the number of steps from rhs to lhs
     */
    friend constexpr difference_type operator-(const EnumIterator& lhs, const EnumIterator& rhs) noexcept {
        return static_cast<difference_type>(lhs.position_ - rhs.position_);
    }

    /**
     * @brief Compares positions.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return true if both are at the same position
     */
    friend constexpr bool operator==(const EnumIterator& lhs, const EnumIterator& rhs) noexcept = default;

    /**
     * @brief Orders positions by integer value.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the ordering of the positions
     */
    friend constexpr std::strong_ordering operator<=>(const EnumIterator& lhs,
                                                      const EnumIterator& rhs) noexcept = default;

  private:
    std::intmax_t position_ = 0;
};

/**
 * @brief A range of enum values, by default every value within EnumLimits<E>.
 * @details The range is half-open and holds only its two bounds.
 * @attention Values in gaps without an enumerator are included.
 * @attention Values of an unsigned 64-bit enum above INT64_MAX wrap to negative positions, so a range up to one is
 * empty or wrong.
 */
template <typename E>
    requires std::is_enum_v<E>
class IterateEnum {
  public:
    using iterator = EnumIterator<E>;
    using const_iterator = iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = reverse_iterator;
    using value_type = E;
    using underlying_type = std::underlying_type_t<E>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    /** @brief The enum value itself, not a reference. */
    using reference = E;
    /** @brief The enum value itself, not a reference. */
    using const_reference = E;

    /**
     * @brief Creates the range of all values within EnumLimits<E>.
     */
    constexpr IterateEnum() noexcept
        : first_(iterator::fromPosition(EnumLimits<E>::first)), last_(iterator::fromPosition(EnumLimits<E>::end)) {}

    /**
     * @brief Creates the range [first, last).
     * @param first The first value of the range
     * @param last One past the last value of the range
     * @attention last is excluded. If last is lower than first the range is empty.
     */
    constexpr IterateEnum(E first, E last) noexcept : first_(first), last_(last) {
        if (last_ < first_) {
            last_ = first_;
        }
    }

    /**
     * @brief Iterator to the first value.
     * @return the iterator
     */
    constexpr iterator begin() const noexcept { return first_; }

    /**
     * @brief Iterator to the first value.
     * @return the iterator
     */
    constexpr const_iterator cbegin() const noexcept { return first_; }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr iterator end() const noexcept { return last_; }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr const_iterator cend() const noexcept { return last_; }

    /**
     * @brief Reverse iterator to the last value.
     * @return the iterator
     */
    constexpr reverse_iterator rbegin() const noexcept { return reverse_iterator(last_); }

    /**
     * @brief Reverse iterator to the last value.
     * @return the iterator
     */
    constexpr const_reverse_iterator crbegin() const noexcept { return reverse_iterator(last_); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr reverse_iterator rend() const noexcept { return reverse_iterator(first_); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr const_reverse_iterator crend() const noexcept { return reverse_iterator(first_); }

    /**
     * @brief Checks whether the range holds no values.
     * @return true if empty
     */
    constexpr bool empty() const noexcept { return first_ == last_; }

    /**
     * @brief Number of values in the range.
     * @return the number of values
     */
    constexpr size_type size() const noexcept { return static_cast<size_type>(last_ - first_); }

    /**
     * @brief Same as size().
     * @return the number of values
     */
    constexpr size_type max_size() const noexcept { return size(); }

    /**
     * @brief Compares bounds.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return true if both have the same bounds
     */
    friend constexpr bool operator==(const IterateEnum& lhs, const IterateEnum& rhs) noexcept = default;

    /**
     * @brief Orders by first bound, then by end bound.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the ordering
     */
    friend constexpr std::strong_ordering operator<=>(const IterateEnum& lhs,
                                                      const IterateEnum& rhs) noexcept = default;

  private:
    iterator first_;
    iterator last_;
};

} // namespace enums
