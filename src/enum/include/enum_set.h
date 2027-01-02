#pragma once

#include "enum_limits.h"

#include <algorithm>
#include <array>
#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

namespace enums {

/**
 * @brief A set of enum values stored as a fixed-size bit mask, with a std::set-like interface.
 * @details Holds the values from max(EnumLimits<E>::first, 0) up to EnumLimits<E>::end. Insertion, removal and
 * lookup are constant time and nothing is allocated. Iteration is in ascending integer order.
 * @attention Negative enumerators are not storable. insert returns {end(), false} for them and for any other
 * value outside the range.
 * @attention Values in gaps without an enumerator are storable.
 * @attention Iterators hold a position in one set object. insert and erase invalidate none; after swap or
 * assignment they still refer to the same object. Dereferencing returns the enum by value.
 * @attention Moving a set copies it, so the source keeps its elements.
 */
template <typename E>
    requires std::is_enum_v<E>
class EnumSet {
  public:
    /** @brief Lowest storable value: EnumLimits<E>::first, but at least 0. */
    static constexpr std::intmax_t FirstValue = EnumLimits<E>::first > 0 ? EnumLimits<E>::first : 0;
    /** @brief One past the highest storable value, never below FirstValue. */
    static constexpr std::intmax_t EndValue = EnumLimits<E>::end > FirstValue ? EnumLimits<E>::end : FirstValue;
    /** @brief Number of storable values. */
    static constexpr std::size_t Count = static_cast<std::size_t>(EndValue - FirstValue);

    using key_type = E;
    using value_type = E;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    /** @brief The enum value itself, not a reference. */
    using reference = E;
    /** @brief The enum value itself, not a reference. */
    using const_reference = E;

    /**
     * @brief Bidirectional iterator over the elements of an EnumSet.
     * @attention The legacy iterator_category is input_iterator_tag, since operator* does not return a reference.
     */
    class Iterator {
      public:
        using value_type = E;
        using difference_type = std::ptrdiff_t;
        /** @brief The enum value itself, not a reference. */
        using const_reference = E;
        using size_type = std::size_t;
        /** @brief The enum value itself, not a reference. */
        using reference = E;
        using iterator_concept = std::bidirectional_iterator_tag;
        /** @brief Input only for legacy algorithms, since operator* returns by value. */
        using iterator_category = std::input_iterator_tag;

        /**
         * @brief Creates a singular iterator.
         */
        constexpr Iterator() noexcept = default;

        /**
         * @brief Reads the element.
         * @details Still returns the value after the element has been erased.
         * @return the enum value
         * @attention end() must not be dereferenced.
         */
        constexpr E operator*() const noexcept {
            return static_cast<E>(
                static_cast<std::underlying_type_t<E>>(FirstValue + static_cast<std::intmax_t>(index_)));
        }

        /**
         * @brief Steps to the next element in the set.
         * @return this iterator
         */
        constexpr Iterator& operator++() noexcept {
            index_ = set_->findFrom(index_ + 1);
            return *this;
        }

        /**
         * @brief Steps to the next element in the set.
         * @return the iterator before the step
         */
        constexpr Iterator operator++(int) noexcept {
            const Iterator result = *this;
            ++*this;
            return result;
        }

        /**
         * @brief Steps to the previous element in the set.
         * @return this iterator
         */
        constexpr Iterator& operator--() noexcept {
            index_ = set_->findBefore(index_);
            return *this;
        }

        /**
         * @brief Steps to the previous element in the set.
         * @return the iterator before the step
         */
        constexpr Iterator operator--(int) noexcept {
            const Iterator result = *this;
            --*this;
            return result;
        }

        /**
         * @brief Compares set and position.
         * @param lhs Left operand
         * @param rhs Right operand
         * @return true if equal
         */
        friend constexpr bool operator==(const Iterator& lhs, const Iterator& rhs) noexcept = default;

        /**
         * @brief Orders two iterators of one set by position.
         * @param lhs Left operand
         * @param rhs Right operand
         * @return the ordering
         */
        friend constexpr std::strong_ordering operator<=>(const Iterator& lhs, const Iterator& rhs) noexcept {
            return lhs.index_ <=> rhs.index_;
        }

      private:
        friend class EnumSet;

        const EnumSet* set_ = nullptr;
        std::size_t index_ = 0;
    };

    using iterator = Iterator;
    using const_iterator = Iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = reverse_iterator;

    /**
     * @brief Checks whether a value can be stored.
     * @param value The value
     * @return true if within [FirstValue, EndValue)
     */
    static constexpr bool inRange(E value) noexcept {
        const auto number = static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(value));
        return number >= FirstValue && number < EndValue;
    }

    /**
     * @brief Zero-based slot of a storable value.
     * @param value A value for which inRange is true
     * @return value - FirstValue
     * @attention The result is meaningless for a value that is not storable.
     */
    static constexpr std::size_t indexOf(E value) noexcept {
        return static_cast<std::size_t>(static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(value)) -
                                        FirstValue);
    }

    /**
     * @brief Creates an empty set.
     */
    constexpr EnumSet() noexcept = default;

    /**
     * @brief Creates a set from a list of values.
     * @param values Values to insert; unstorable ones are skipped
     */
    constexpr EnumSet(std::initializer_list<E> values) noexcept { insert(values); }

    /**
     * @brief Creates a set from a range of values.
     * @param range Values to insert; unstorable ones are skipped
     * @attention The range must be iterable as const, which a std::views::filter is not.
     */
    template <std::ranges::input_range TRange>
        requires std::convertible_to<std::ranges::range_reference_t<const TRange&>, E>
    explicit constexpr EnumSet(const TRange& range) {
        for (E value : range) {
            insert(value);
        }
    }

    /**
     * @brief Iterator to the first element.
     * @return the iterator, or end() if empty
     */
    constexpr iterator begin() const noexcept { return at(findFrom(0)); }

    /**
     * @brief Iterator to the first element.
     * @return the iterator, or end() if empty
     */
    constexpr iterator cbegin() const noexcept { return begin(); }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr iterator end() const noexcept { return at(Count); }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr iterator cend() const noexcept { return end(); }

    /**
     * @brief Reverse iterator to the last element.
     * @return the iterator
     */
    constexpr reverse_iterator rbegin() const noexcept { return reverse_iterator(end()); }

    /**
     * @brief Reverse iterator to the last element.
     * @return the iterator
     */
    constexpr reverse_iterator crbegin() const noexcept { return rbegin(); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr reverse_iterator rend() const noexcept { return reverse_iterator(begin()); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr reverse_iterator crend() const noexcept { return rend(); }

    /**
     * @brief Checks whether the set has no elements.
     * @return true if empty
     */
    constexpr bool empty() const noexcept { return size_ == 0; }

    /**
     * @brief Number of elements.
     * @return the number of elements
     */
    constexpr size_type size() const noexcept { return size_; }

    /**
     * @brief Number of storable values.
     * @return Count
     */
    constexpr size_type max_size() const noexcept { return Count; }

    /**
     * @brief Removes all elements.
     */
    constexpr void clear() noexcept {
        words_ = {};
        size_ = 0;
    }

    /**
     * @brief Inserts a value.
     * @param value The value
     * @return the element and true if inserted; the element and false if present; {end(), false} if unstorable
     */
    constexpr std::pair<iterator, bool> insert(E value) noexcept {
        if (!inRange(value)) {
            return {end(), false};
        }
        const std::size_t index = indexOf(value);
        const bool added = !contains(value);
        if (added) {
            words_[index / WordBits] |= maskOf(index);
            ++size_;
        }
        return {at(index), added};
    }

    /**
     * @brief Inserts a value, ignoring the hint.
     * @param hint Unused
     * @param value The value
     * @return iterator to the element, or end() if unstorable
     */
    constexpr iterator insert([[maybe_unused]] const_iterator hint, E value) noexcept { return insert(value).first; }

    /**
     * @brief Inserts a range of values, skipping unstorable ones.
     * @param first Start of the range
     * @param last End of the range
     */
    template <std::input_iterator InputIt>
        requires std::convertible_to<std::iter_reference_t<InputIt>, E>
    constexpr void insert(InputIt first, InputIt last) {
        for (; first != last; ++first) {
            insert(static_cast<E>(*first));
        }
    }

    /**
     * @brief Inserts a list of values, skipping unstorable ones.
     * @param values The values
     */
    constexpr void insert(std::initializer_list<E> values) noexcept {
        for (const E value : values) {
            insert(value);
        }
    }

    /**
     * @brief Constructs a value and inserts it.
     * @param args Arguments to brace-initialise E with
     * @return as insert(E)
     */
    template <typename... Args> constexpr std::pair<iterator, bool> emplace(Args&&... args) {
        return insert(E{std::forward<Args>(args)...});
    }

    /**
     * @brief Constructs a value and inserts it, ignoring the hint.
     * @param hint Unused
     * @param args Arguments to brace-initialise E with
     * @return iterator to the element, or end() if unstorable
     */
    template <typename... Args> constexpr iterator emplace_hint([[maybe_unused]] const_iterator hint, Args&&... args) {
        return emplace(std::forward<Args>(args)...).first;
    }

    /**
     * @brief Removes the element at an iterator.
     * @param pos Iterator into this set
     * @return iterator to the following element
     * @attention If the element at pos is not in the set, nothing is removed and end() is returned.
     */
    constexpr iterator erase(const_iterator pos) noexcept {
        if (pos.index_ >= Count || erase(*pos) == 0) {
            return end();
        }
        return ++pos;
    }

    /**
     * @brief Removes a range of elements.
     * @param first Start of the range
     * @param last End of the range
     * @return last
     */
    constexpr iterator erase(const_iterator first, const_iterator last) noexcept {
        for (; first != last; ++first) {
            erase(*first);
        }
        return last;
    }

    /**
     * @brief Removes a value.
     * @param key The value
     * @return 1 if removed, otherwise 0
     */
    constexpr size_type erase(E key) noexcept {
        if (!contains(key)) {
            return 0;
        }
        const std::size_t index = indexOf(key);
        words_[index / WordBits] &= ~maskOf(index);
        --size_;
        return 1;
    }

    /**
     * @brief Exchanges contents with another set.
     * @param other The other set
     */
    constexpr void swap(EnumSet& other) noexcept {
        std::swap(words_, other.words_);
        std::swap(size_, other.size_);
    }

    /**
     * @brief Moves the elements missing here from source into this set.
     * @details Elements already present here stay in source. Merging a set with itself does nothing.
     * @param source Set to take elements from
     */
    constexpr void merge(EnumSet& source) noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) {
            const std::uint64_t moved = source.words_[i] & ~words_[i];
            words_[i] |= moved;
            source.words_[i] &= ~moved;
        }
        recount();
        source.recount();
    }

    /**
     * @brief Moves the elements missing here from source into this set.
     * @details Elements already present here stay in source.
     * @param source Set to take elements from
     */
    constexpr void merge(EnumSet&& source) noexcept { merge(source); }

    /**
     * @brief Counts elements equal to a value.
     * @param key The value
     * @return 1 if present, otherwise 0
     */
    constexpr size_type count(E key) const noexcept { return contains(key) ? 1 : 0; }

    /**
     * @brief Checks whether a value is in the set.
     * @param key The value
     * @return true if present
     */
    constexpr bool contains(E key) const noexcept {
        if (!inRange(key)) {
            return false;
        }
        const std::size_t index = indexOf(key);
        return (words_[index / WordBits] & maskOf(index)) != 0;
    }

    /**
     * @brief Looks up a value.
     * @param key The value
     * @return iterator to it, or end()
     */
    constexpr iterator find(E key) const noexcept { return contains(key) ? at(indexOf(key)) : end(); }

    /**
     * @brief First element not lower than a value.
     * @details Values are compared as integers.
     * @param key The value, which need not be storable
     * @return the iterator, or end()
     */
    constexpr iterator lower_bound(E key) const noexcept {
        const auto number = static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(key));
        if (number < FirstValue) {
            return begin();
        }
        return number < EndValue ? at(findFrom(indexOf(key))) : end();
    }

    /**
     * @brief First element greater than a value.
     * @details Values are compared as integers.
     * @param key The value, which need not be storable
     * @return the iterator, or end()
     */
    constexpr iterator upper_bound(E key) const noexcept {
        const auto number = static_cast<std::intmax_t>(static_cast<std::underlying_type_t<E>>(key));
        if (number < FirstValue) {
            return begin();
        }
        return number < EndValue ? at(findFrom(indexOf(key) + 1)) : end();
    }

    /**
     * @brief Range of elements equal to a value.
     * @details For an absent element both ends are lower_bound(key), as for std::set.
     * @param key The value
     * @return {lower_bound(key), upper_bound(key)}
     */
    constexpr std::pair<iterator, iterator> equal_range(E key) const noexcept {
        return {lower_bound(key), upper_bound(key)};
    }

    /**
     * @brief Counts the element made from a key of another type.
     * @param key Braces must be able to make an E from it
     * @return 0 or 1
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr size_type count(const K& key) const noexcept(noexcept(E{key})) {
        return count(E{key});
    }

    /**
     * @brief Checks for the element made from a key of another type.
     * @param key Braces must be able to make an E from it
     * @return true if it is in the set
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr bool contains(const K& key) const noexcept(noexcept(E{key})) {
        return contains(E{key});
    }

    /**
     * @brief Finds the element made from a key of another type.
     * @param key Braces must be able to make an E from it
     * @return the element, or end()
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr iterator find(const K& key) const noexcept(noexcept(E{key})) {
        return find(E{key});
    }

    /**
     * @brief First element not before the one made from a key of another type.
     * @param key Braces must be able to make an E from it
     * @return the element, or end()
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr iterator lower_bound(const K& key) const noexcept(noexcept(E{key})) {
        return lower_bound(E{key});
    }

    /**
     * @brief First element after the one made from a key of another type.
     * @param key Braces must be able to make an E from it
     * @return the element, or end()
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr iterator upper_bound(const K& key) const noexcept(noexcept(E{key})) {
        return upper_bound(E{key});
    }

    /**
     * @brief Range of the element made from a key of another type.
     * @details For an absent element both ends are lower_bound(key), as for std::set.
     * @param key Braces must be able to make an E from it
     * @return lower_bound and upper_bound
     * @attention An integer whose type does not convert to E's underlying type without narrowing is rejected, even a
     * literal.
     */
    template <typename K>
        requires requires(const K& key) { E{key}; }
    constexpr std::pair<iterator, iterator> equal_range(const K& key) const noexcept(noexcept(E{key})) {
        return equal_range(E{key});
    }

    /**
     * @brief Replaces this set with its union with another.
     * @param rhs The other set
     * @return this set
     */
    constexpr EnumSet& operator|=(const EnumSet& rhs) noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) {
            words_[i] |= rhs.words_[i];
        }
        recount();
        return *this;
    }

    /**
     * @brief Computes the union of two sets.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the union
     */
    friend constexpr EnumSet operator|(const EnumSet& lhs, const EnumSet& rhs) noexcept {
        EnumSet result = lhs;
        result |= rhs;
        return result;
    }

    /**
     * @brief Replaces this set with its intersection with another.
     * @param rhs The other set
     * @return this set
     */
    constexpr EnumSet& operator&=(const EnumSet& rhs) noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) {
            words_[i] &= rhs.words_[i];
        }
        recount();
        return *this;
    }

    /**
     * @brief Computes the intersection of two sets.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the intersection
     */
    friend constexpr EnumSet operator&(const EnumSet& lhs, const EnumSet& rhs) noexcept {
        EnumSet result = lhs;
        result &= rhs;
        return result;
    }

    /**
     * @brief Replaces this set with its symmetric difference with another.
     * @param rhs The other set
     * @return this set
     */
    constexpr EnumSet& operator^=(const EnumSet& rhs) noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) {
            words_[i] ^= rhs.words_[i];
        }
        recount();
        return *this;
    }

    /**
     * @brief Computes the symmetric difference of two sets.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the symmetric difference
     */
    friend constexpr EnumSet operator^(const EnumSet& lhs, const EnumSet& rhs) noexcept {
        EnumSet result = lhs;
        result ^= rhs;
        return result;
    }

    /**
     * @brief Computes the complement within the storable values.
     * @return all storable values not in this set
     * @attention Includes values in gaps that have no enumerator. Empty if Count is 0.
     */
    constexpr EnumSet operator~() const noexcept {
        EnumSet result;
        for (std::size_t i = 0; i < words_.size(); ++i) {
            result.words_[i] = ~words_[i];
        }
        if constexpr (Count % WordBits != 0) {
            result.words_.back() &= maskOf(Count) - 1;
        }
        result.size_ = Count - size_;
        return result;
    }

    /**
     * @brief Compares elements.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return true if both hold the same values
     */
    friend constexpr bool operator==(const EnumSet& lhs, const EnumSet& rhs) noexcept = default;

    /**
     * @brief Orders sets by their bit masks.
     * @details Compares the 64-bit words of the mask as integers, starting with the word holding the lowest values.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the ordering
     * @attention Not a lexicographical comparison of the elements, unlike std::set.
     */
    friend constexpr std::strong_ordering operator<=>(const EnumSet& lhs, const EnumSet& rhs) noexcept = default;

    /**
     * @brief Exchanges the contents of two sets.
     * @param lhs One set
     * @param rhs The other set
     */
    friend constexpr void swap(EnumSet& lhs, EnumSet& rhs) noexcept { lhs.swap(rhs); }

  private:
    static constexpr std::size_t WordBits = 64;

    /**
     * @brief Bit of a slot within its word.
     * @param index The slot
     * @return a mask with that bit set
     */
    static constexpr std::uint64_t maskOf(std::size_t index) noexcept { return std::uint64_t{1} << (index % WordBits); }

    /**
     * @brief Finds the first element at or after a slot.
     * @param index Slot to start at
     * @return the element's slot, or Count
     */
    constexpr std::size_t findFrom(std::size_t index) const noexcept {
        while (index < Count) {
            const std::uint64_t bits = words_[index / WordBits] >> (index % WordBits);
            if (bits != 0) {
                return std::min(index + static_cast<std::size_t>(std::countr_zero(bits)), Count);
            }
            index = (index / WordBits + 1) * WordBits;
        }
        return Count;
    }

    /**
     * @brief Finds the last element before a slot.
     * @param index Slot to search below, at most Count
     * @return the element's slot, or Count if there is none
     */
    constexpr std::size_t findBefore(std::size_t index) const noexcept {
        while (index > 0) {
            const std::size_t last = index - 1;
            const std::uint64_t bits = words_[last / WordBits] << (WordBits - 1 - last % WordBits);
            if (bits != 0) {
                return last - static_cast<std::size_t>(std::countl_zero(bits));
            }
            index = last / WordBits * WordBits;
        }
        return Count;
    }

    /**
     * @brief Creates an iterator to a slot of this set.
     * @param index The slot, or Count for the end
     * @return the iterator
     */
    constexpr iterator at(std::size_t index) const noexcept {
        iterator result;
        result.set_ = this;
        result.index_ = index;
        return result;
    }

    /** @brief Recomputes size_ from the bit mask. */
    constexpr void recount() noexcept {
        size_ = 0;
        for (const std::uint64_t word : words_) {
            size_ += static_cast<size_type>(std::popcount(word));
        }
    }

    std::array<std::uint64_t, (Count + WordBits - 1) / WordBits> words_{};
    size_type size_ = 0;
};

} // namespace enums
