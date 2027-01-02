#pragma once

#include "enum_set.h"

#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace enums {

/**
 * @brief A map from enum keys to values in inline storage, with a std::map-like interface.
 * @details Has one slot per storable value of EnumSet<K>, so lookup, insertion and removal are constant time and
 * nothing is allocated. Iteration is in ascending key order.
 * @attention Negative enumerators and other values outside EnumSet<K>'s range cannot be keys: insertion throws
 * std::out_of_range, lookup finds nothing.
 * @attention Iterators return a std::pair proxy by value instead of a reference to a stored pair, and have
 * iterator_category input_iterator_tag.
 * @attention In C++20, iterator models the std iterator concepts only if T is copy constructible, and const_iterator
 * only if it is not, so a const map of copyable values is not a std::ranges::input_range. In C++23 both always do.
 * @attention With libc++, iterator_category is bidirectional_iterator_tag instead, since its std::reverse_iterator
 * rejects an iterator that is neither that nor a std::bidirectional_iterator.
 * @attention Values live inside the map object, so sizeof grows with the enum. Moving and swapping move element
 * by element; references and iterators do not follow the elements.
 * @attention insert invalidates no iterators or references. erase invalidates only those of the erased element.
 */
template <typename K, typename T>
    requires std::is_enum_v<K>
class EnumMap {
  public:
    using key_type = K;
    using mapped_type = T;
    using value_type = std::pair<const K, T>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    /** @brief The set type holding the keys that are present. */
    using key_set_type = EnumSet<K>;

    /**
     * @brief Bidirectional iterator over the entries of an EnumMap.
     */
    template <bool IsConst> class Iterator {
      public:
        using value_type = std::pair<const K, T>;
        using difference_type = std::ptrdiff_t;
        /** @brief A proxy returned by value: the key and a reference to the value. */
        using reference = std::pair<const K, std::conditional_t<IsConst, const T, T>&>;
        /** @brief A proxy with a const reference to the value. */
        using const_reference = std::pair<const K, const T&>;
        using key_type = K;
        using mapped_type = T;
        using size_type = std::size_t;
        using iterator_concept = std::bidirectional_iterator_tag;
#ifdef _LIBCPP_VERSION
        /** @brief Claims more than a proxy allows, as libc++ needs it for std::reverse_iterator. */
        using iterator_category = std::bidirectional_iterator_tag;
#else
        /** @brief Input only for legacy algorithms, since operator* returns a proxy. */
        using iterator_category = std::input_iterator_tag;
#endif

        /**
         * @brief Holds a reference pair so that operator-> has something to point to.
         */
        struct ArrowProxy {
            /** @brief The key and a reference to its value. */
            reference ref;

            /**
             * @brief Accesses the held pair.
             * @return pointer to the pair
             */
            constexpr reference* operator->() noexcept { return &ref; }
        };
        /** @brief A proxy returned by operator->, not a raw pointer. */
        using pointer = ArrowProxy;

        /**
         * @brief Creates a singular iterator.
         */
        constexpr Iterator() noexcept = default;

        /**
         * @brief Converts an iterator to a const iterator.
         * @param other The iterator
         */
        template <bool OtherConst>
            requires(IsConst && !OtherConst)
        constexpr Iterator(const Iterator<OtherConst>& other) noexcept : map_(other.map_), key_(other.key_) {}

        /**
         * @brief Reads the entry.
         * @return the key and a reference to the value
         * @attention end() must not be dereferenced.
         */
        constexpr reference operator*() const noexcept {
            const K key = *key_;
            return reference(key, map_->valueAt(key));
        }

        /**
         * @brief Accesses the entry's members.
         * @return a proxy holding the entry
         */
        constexpr ArrowProxy operator->() const noexcept { return ArrowProxy{**this}; }

        /**
         * @brief Steps to the next entry.
         * @return this iterator
         */
        constexpr Iterator& operator++() noexcept {
            ++key_;
            return *this;
        }

        /**
         * @brief Steps to the next entry.
         * @return the iterator before the step
         */
        constexpr Iterator operator++(int) noexcept {
            const Iterator result = *this;
            ++key_;
            return result;
        }

        /**
         * @brief Steps to the previous entry.
         * @return this iterator
         */
        constexpr Iterator& operator--() noexcept {
            --key_;
            return *this;
        }

        /**
         * @brief Steps to the previous entry.
         * @return the iterator before the step
         */
        constexpr Iterator operator--(int) noexcept {
            const Iterator result = *this;
            --key_;
            return result;
        }

        /**
         * @brief Compares map and position.
         * @param other The other iterator, const or not
         * @return true if equal
         */
        template <bool OtherConst> constexpr bool operator==(const Iterator<OtherConst>& other) const noexcept {
            return map_ == other.map_ && key_ == other.key_;
        }

      private:
        friend class EnumMap;
        template <bool> friend class Iterator;

        /**
         * @brief Creates an iterator at a key of a map.
         * @param map The map
         * @param key Position in the set of present keys
         */
        constexpr Iterator(std::conditional_t<IsConst, const EnumMap*, EnumMap*> map,
                           typename key_set_type::const_iterator key) noexcept
            : map_(map), key_(key) {}

        std::conditional_t<IsConst, const EnumMap*, EnumMap*> map_ = nullptr;
        typename key_set_type::const_iterator key_{};
    };

    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    /** @brief A proxy value, not a reference to a stored pair. */
    using reference = typename iterator::reference;
    /** @brief A proxy value with a const mapped value. */
    using const_reference = typename const_iterator::reference;

    /**
     * @brief Creates an empty map.
     */
    constexpr EnumMap() noexcept = default;

    /**
     * @brief Copies another map.
     * @details If copying a value throws, the values already copied are destroyed.
     * @param other The map to copy
     */
    constexpr EnumMap(const EnumMap& other)
        requires std::copy_constructible<T>
        : EnumMap() {
        takeFrom(other);
    }

    /**
     * @brief Moves the entries of another map.
     * @details If moving a value throws, other keeps all its entries, some of them moved from.
     * @param other The map to move from
     * @attention other is left empty.
     */
    constexpr EnumMap(EnumMap&& other) noexcept(std::is_nothrow_move_constructible_v<T>) : EnumMap() {
        takeFrom(std::move(other));
        other.clear();
    }

    /**
     * @brief Creates a map from a list of entries.
     * @details Throws std::out_of_range if the key is not storable.
     * @param values The entries; the first of equal keys wins
     */
    constexpr EnumMap(std::initializer_list<value_type> values) : EnumMap() { insert(values); }

    /**
     * @brief Creates a map from a range of entries.
     * @details The first of equal keys wins. Throws std::out_of_range if the key is not storable.
     * @param first Start of the range
     * @param last End of the range
     */
    template <std::input_iterator InputIt> constexpr EnumMap(InputIt first, InputIt last) : EnumMap() {
        insert(first, last);
    }

    /**
     * @brief Destroys all values.
     */
    constexpr ~EnumMap() { clear(); }

    /**
     * @brief Replaces the contents with a copy.
     * @details If copying throws, the map is left holding the entries copied so far.
     * @param other The map to copy
     * @return this map
     */
    constexpr EnumMap& operator=(const EnumMap& other)
        requires std::copy_constructible<T>
    {
        if (this != &other) {
            clear();
            takeFrom(other);
        }
        return *this;
    }

    /**
     * @brief Replaces the contents by moving.
     * @details If moving a value throws, other keeps all its entries, some of them moved from.
     * @param other The map to move from
     * @return this map
     * @attention other is left empty, except on self-assignment, which does nothing.
     */
    constexpr EnumMap& operator=(EnumMap&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if (this != &other) {
            clear();
            takeFrom(std::move(other));
            other.clear();
        }
        return *this;
    }

    /**
     * @brief Replaces the contents with a list of entries.
     * @details The first of equal keys wins. Throws std::out_of_range if a key is not storable; the old
     * contents are then lost and the entries before the failing one are kept.
     * @param values The entries
     * @return this map
     */
    constexpr EnumMap& operator=(std::initializer_list<value_type> values) {
        clear();
        insert(values);
        return *this;
    }

    /**
     * @brief Iterator to the first entry.
     * @return the iterator
     */
    constexpr iterator begin() noexcept { return iterator(this, present_.begin()); }

    /**
     * @brief Iterator to the first entry.
     * @return the iterator
     */
    constexpr const_iterator begin() const noexcept { return const_iterator(this, present_.begin()); }

    /**
     * @brief Iterator to the first entry.
     * @return the iterator
     */
    constexpr const_iterator cbegin() const noexcept { return begin(); }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr iterator end() noexcept { return iterator(this, present_.end()); }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr const_iterator end() const noexcept { return const_iterator(this, present_.end()); }

    /**
     * @brief Past-the-end iterator.
     * @return the iterator
     */
    constexpr const_iterator cend() const noexcept { return end(); }

    /**
     * @brief Reverse iterator to the last entry.
     * @return the iterator
     */
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }

    /**
     * @brief Reverse iterator to the last entry.
     * @return the iterator
     */
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }

    /**
     * @brief Reverse iterator to the last entry.
     * @return the iterator
     */
    constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }

    /**
     * @brief Past-the-end reverse iterator.
     * @return the iterator
     */
    constexpr const_reverse_iterator crend() const noexcept { return rend(); }

    /**
     * @brief Checks whether the map has no entries.
     * @return true if empty
     */
    constexpr bool empty() const noexcept { return present_.empty(); }

    /**
     * @brief Number of entries.
     * @return the number of entries
     */
    constexpr size_type size() const noexcept { return present_.size(); }

    /**
     * @brief Number of storable keys.
     * @return key_set_type::Count
     */
    constexpr size_type max_size() const noexcept { return key_set_type::Count; }

    /**
     * @brief Accesses the value of an existing key.
     * @details Throws std::out_of_range if the key is absent.
     * @param key The key
     * @return the value
     */
    constexpr T& at(K key) {
        if (!contains(key)) {
            throw std::out_of_range("EnumMap::at");
        }
        return valueAt(key);
    }

    /**
     * @brief Accesses the value of an existing key.
     * @details Throws std::out_of_range if the key is absent.
     * @param key The key
     * @return the value
     */
    constexpr const T& at(K key) const {
        if (!contains(key)) {
            throw std::out_of_range("EnumMap::at");
        }
        return valueAt(key);
    }

    /**
     * @brief Accesses a value, inserting a value-initialised one if absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param key The key
     * @return the value
     */
    constexpr T& operator[](K key) {
        if (!contains(key)) {
            construct(key);
        }
        return valueAt(key);
    }

    /**
     * @brief Destroys all entries.
     */
    constexpr void clear() noexcept {
        for (const K key : present_) {
            std::destroy_at(&slots_[key_set_type::indexOf(key)].value);
        }
        present_.clear();
    }

    /**
     * @brief Inserts an entry if its key is absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param value The entry
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    constexpr std::pair<iterator, bool> insert(const value_type& value) {
        return try_emplace(value.first, value.second);
    }

    /**
     * @brief Inserts an entry if its key is absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param value The entry to move from
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    constexpr std::pair<iterator, bool> insert(value_type&& value) {
        return try_emplace(value.first, std::move(value.second));
    }

    /**
     * @brief Inserts from a pair-like object if the key is absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param value The pair
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    template <typename P>
        requires std::constructible_from<std::pair<const K, T>, P&&>
    constexpr std::pair<iterator, bool> insert(P&& value) {
        return emplace(std::forward<P>(value));
    }

    /**
     * @brief Inserts an entry if absent, ignoring the hint.
     * @details Throws std::out_of_range if the key is not storable.
     * @param hint Unused
     * @param value The entry
     * @return the entry with that key
     */
    constexpr iterator insert([[maybe_unused]] const_iterator hint, const value_type& value) {
        return insert(value).first;
    }

    /**
     * @brief Inserts an entry if absent, ignoring the hint.
     * @details Throws std::out_of_range if the key is not storable.
     * @param hint Unused
     * @param value The entry to move from
     * @return the entry with that key
     */
    constexpr iterator insert([[maybe_unused]] const_iterator hint, value_type&& value) {
        return insert(std::move(value)).first;
    }

    /**
     * @brief Inserts a range of entries with absent keys.
     * @details Throws std::out_of_range if the key is not storable. Entries before the failing one stay inserted.
     * @param first Start of the range
     * @param last End of the range
     */
    template <std::input_iterator InputIt> constexpr void insert(InputIt first, InputIt last) {
        for (; first != last; ++first) {
            emplace(*first);
        }
    }

    /**
     * @brief Inserts a list of entries with absent keys.
     * @details Throws std::out_of_range if the key is not storable. Entries before the failing one stay inserted.
     * @param values The entries
     */
    constexpr void insert(std::initializer_list<value_type> values) {
        for (const value_type& value : values) {
            insert(value);
        }
    }

    /**
     * @brief Inserts a value, or assigns to the existing one.
     * @details Throws std::out_of_range if the key is not storable.
     * @param key The key
     * @param obj The value
     * @return the entry and true if inserted
     */
    template <typename M> constexpr std::pair<iterator, bool> insert_or_assign(K key, M&& obj) {
        if (contains(key)) {
            valueAt(key) = std::forward<M>(obj);
            return {find(key), false};
        }
        return {construct(key, std::forward<M>(obj)), true};
    }

    /**
     * @brief Inserts or assigns, ignoring the hint.
     * @details Throws std::out_of_range if the key is not storable.
     * @param hint Unused
     * @param key The key
     * @param obj The value
     * @return the entry
     */
    template <typename M> constexpr iterator insert_or_assign([[maybe_unused]] const_iterator hint, K key, M&& obj) {
        return insert_or_assign(key, std::forward<M>(obj)).first;
    }

    /**
     * @brief Constructs an entry if the key is absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param key Builds the key
     * @param value Builds the value
     * @return the entry and true if inserted, otherwise the existing entry and false
     * @attention Unlike std::map, no value is constructed when the key is present.
     */
    template <typename KeyArg, typename V>
        requires std::constructible_from<K, KeyArg&&> && std::constructible_from<T, V&&>
    constexpr std::pair<iterator, bool> emplace(KeyArg&& key, V&& value) {
        return try_emplace(K(std::forward<KeyArg>(key)), std::forward<V>(value));
    }

    /**
     * @brief Constructs an entry from a pair-like object if absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param pair Holds the key and the value argument
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    template <typename P>
        requires(std::tuple_size_v<std::remove_cvref_t<P>> == 2)
    constexpr std::pair<iterator, bool> emplace(P&& pair) {
        using std::get;
        return emplace(get<0>(std::forward<P>(pair)), get<1>(std::forward<P>(pair)));
    }

    /**
     * @brief Constructs an entry piecewise if the key is absent.
     * @details Throws std::out_of_range if the key is not storable.
     * @param tag std::piecewise_construct
     * @param keyArgs Arguments for the key
     * @param valueArgs Arguments for the value
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    template <typename... KArgs, typename... VArgs>
    constexpr std::pair<iterator, bool> emplace([[maybe_unused]] std::piecewise_construct_t tag,
                                                std::tuple<KArgs...> keyArgs, std::tuple<VArgs...> valueArgs) {
        const K key = std::make_from_tuple<K>(std::move(keyArgs));
        return std::apply([&](auto&&... args) { return try_emplace(key, std::forward<decltype(args)>(args)...); },
                          std::move(valueArgs));
    }

    /**
     * @brief Calls emplace, ignoring the hint.
     * @details Throws std::out_of_range if the key is not storable.
     * @param hint Unused
     * @param args Arguments of emplace
     * @return the entry
     */
    template <typename... Args> constexpr iterator emplace_hint([[maybe_unused]] const_iterator hint, Args&&... args) {
        return emplace(std::forward<Args>(args)...).first;
    }

    /**
     * @brief Constructs a value in place if the key is absent.
     * @details args are left untouched if the key is present. If construction throws, the map is unchanged. Throws
     * std::out_of_range if the key is not storable.
     * @param key The key
     * @param args Arguments for the value
     * @return the entry and true if inserted, otherwise the existing entry and false
     */
    template <typename... Args> constexpr std::pair<iterator, bool> try_emplace(K key, Args&&... args) {
        if (contains(key)) {
            return {find(key), false};
        }
        return {construct(key, std::forward<Args>(args)...), true};
    }

    /**
     * @brief Calls try_emplace, ignoring the hint.
     * @details Throws std::out_of_range if the key is not storable.
     * @param hint Unused
     * @param key The key
     * @param args Arguments for the value
     * @return the entry
     */
    template <typename... Args>
    constexpr iterator try_emplace([[maybe_unused]] const_iterator hint, K key, Args&&... args) {
        return try_emplace(key, std::forward<Args>(args)...).first;
    }

    /**
     * @brief Removes a key.
     * @param key The key
     * @return 1 if removed, otherwise 0
     */
    constexpr size_type erase(K key) noexcept {
        if (!contains(key)) {
            return 0;
        }
        destroy(key);
        return 1;
    }

    /**
     * @brief Removes the entry at an iterator.
     * @param pos Dereferenceable iterator into this map
     * @return the following entry
     */
    constexpr iterator erase(const_iterator pos) noexcept {
        const K key = *pos.key_;
        auto next = pos.key_;
        ++next;
        destroy(key);
        return iterator(this, next);
    }

    /**
     * @brief Removes the entry at an iterator.
     * @param pos Dereferenceable iterator into this map
     * @return the following entry
     */
    constexpr iterator erase(iterator pos) noexcept { return erase(const_iterator(pos)); }

    /**
     * @brief Removes a range of entries.
     * @param first Start of the range
     * @param last End of the range
     * @return last as a mutable iterator
     */
    constexpr iterator erase(const_iterator first, const_iterator last) noexcept {
        while (first != last) {
            first = erase(first);
        }
        return iterator(this, last.key_);
    }

    /**
     * @brief Exchanges contents with another map.
     * @details Moves element by element through a temporary. T need not be move assignable. Swapping with itself
     * does nothing.
     * @param other The other map
     * @attention Invalidates iterators and references of both maps, unlike std::map.
     * @attention If moving a value throws, entries of other may be lost and the maps left partly exchanged.
     */
    constexpr void swap(EnumMap& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if (this == &other) {
            return;
        }
        EnumMap temporary(std::move(other));
        other = std::move(*this);
        *this = std::move(temporary);
    }

    /**
     * @brief Moves the entries with keys missing here from source.
     * @details Entries with keys present here stay in source.
     * @param source Map to take entries from
     * @attention Invalidates references and iterators to the moved entries, unlike std::map.
     */
    constexpr void merge(EnumMap& source) {
        for (const K key : key_set_type(source.present_)) {
            if (!contains(key)) {
                construct(key, std::move(source.valueAt(key)));
                source.destroy(key);
            }
        }
    }

    /**
     * @brief Moves the entries with keys missing here from source.
     * @details Entries with keys present here stay in source.
     * @param source Map to take entries from
     * @attention Invalidates references and iterators to the moved entries, unlike std::map.
     */
    constexpr void merge(EnumMap&& source) { merge(source); }

    /**
     * @brief Counts entries with a key.
     * @param key The key
     * @return 1 if present, otherwise 0
     */
    constexpr size_type count(K key) const noexcept { return contains(key) ? 1 : 0; }

    /**
     * @brief Checks whether a key is present.
     * @param key The key
     * @return true if present
     */
    constexpr bool contains(K key) const noexcept { return present_.contains(key); }

    /**
     * @brief Looks up a key.
     * @param key The key
     * @return the entry, or end()
     */
    constexpr iterator find(K key) noexcept { return iterator(this, present_.find(key)); }

    /**
     * @brief Looks up a key.
     * @param key The key
     * @return the entry, or end()
     */
    constexpr const_iterator find(K key) const noexcept { return const_iterator(this, present_.find(key)); }

    /**
     * @brief First entry with a key not lower than key.
     * @param key The key, which need not be storable
     * @return the entry, or end()
     */
    constexpr iterator lower_bound(K key) noexcept { return iterator(this, present_.lower_bound(key)); }

    /**
     * @brief First entry with a key greater than key.
     * @param key The key, which need not be storable
     * @return the entry, or end()
     */
    constexpr iterator upper_bound(K key) noexcept { return iterator(this, present_.upper_bound(key)); }

    /**
     * @brief Range of entries with a key.
     * @details For an absent key both ends are lower_bound(key), as for std::map.
     * @param key The key
     * @return {lower_bound(key), upper_bound(key)}
     */
    constexpr std::pair<iterator, iterator> equal_range(K key) noexcept { return {lower_bound(key), upper_bound(key)}; }

    /**
     * @brief First entry with a key not lower than key.
     * @param key The key, which need not be storable
     * @return the entry, or end()
     */
    constexpr const_iterator lower_bound(K key) const noexcept {
        return const_iterator(this, present_.lower_bound(key));
    }

    /**
     * @brief First entry with a key greater than key.
     * @param key The key, which need not be storable
     * @return the entry, or end()
     */
    constexpr const_iterator upper_bound(K key) const noexcept {
        return const_iterator(this, present_.upper_bound(key));
    }

    /**
     * @brief Range of entries with a key.
     * @details For an absent key both ends are lower_bound(key), as for std::map.
     * @param key The key
     * @return {lower_bound(key), upper_bound(key)}
     */
    constexpr std::pair<const_iterator, const_iterator> equal_range(K key) const noexcept {
        return {lower_bound(key), upper_bound(key)};
    }

    /**
     * @brief Compares keys and values.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return true if equal
     */
    friend constexpr bool operator==(const EnumMap& lhs, const EnumMap& rhs) {
        if (lhs.present_ != rhs.present_) {
            return false;
        }
        for (const K key : lhs.present_) {
            if (!(lhs.valueAt(key) == rhs.valueAt(key))) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Orders maps lexicographically by entries in key order.
     * @param lhs Left operand
     * @param rhs Right operand
     * @return the ordering
     * @attention Only available if T has operator<=>, unlike std::map, which also accepts a T with only operator<.
     */
    friend constexpr auto operator<=>(const EnumMap& lhs, const EnumMap& rhs)
        requires std::three_way_comparable<T>
    {
        using Ordering = std::compare_three_way_result_t<T>;
        auto left = lhs.begin();
        auto right = rhs.begin();
        for (; left != lhs.end() && right != rhs.end(); ++left, ++right) {
            const auto a = *left;
            const auto b = *right;
            if (const auto order = a.first <=> b.first; order != 0) {
                return Ordering(order);
            }
            if (const auto order = a.second <=> b.second; order != 0) {
                return Ordering(order);
            }
        }
        return Ordering(lhs.size() <=> rhs.size());
    }

    /**
     * @brief Removes the entries that satisfy a predicate.
     * @param map The map
     * @param pred Called with each entry's reference pair
     * @return the number of removed entries
     */
    template <typename Pred> friend constexpr size_type erase_if(EnumMap& map, Pred pred) {
        size_type removed = 0;
        for (auto it = map.begin(); it != map.end();) {
            if (pred(*it)) {
                it = map.erase(it);
                ++removed;
            } else {
                ++it;
            }
        }
        return removed;
    }

    /**
     * @brief Exchanges the contents of two maps.
     * @param lhs One map
     * @param rhs The other map
     * @attention If moving a value throws, entries of rhs may be lost and the maps left partly exchanged.
     */
    friend constexpr void swap(EnumMap& lhs, EnumMap& rhs) noexcept(std::is_nothrow_move_constructible_v<T>) {
        lhs.swap(rhs);
    }

  private:
    /**
     * @brief Uninitialised storage for one value.
     * @details The map constructs and destroys value explicitly; which slots hold one is recorded in present_.
     */
    union Slot {
        /** @brief Activates the dummy member, so that no T is constructed. */
        constexpr Slot() noexcept : dummy() {}
        /**
         * @brief Destroys nothing.
         * @attention A live value must have been destroyed by the map before.
         */
        constexpr ~Slot() {}

        /** @brief Active while the slot holds no value. */
        char dummy;
        /** @brief The value of a present key. */
        T value;
    };

    /**
     * @brief Accesses the slot of a present key.
     * @param key A present key
     * @return the value
     * @attention Unchecked: the key must be present.
     */
    constexpr T& valueAt(K key) noexcept { return slots_[key_set_type::indexOf(key)].value; }

    /**
     * @brief Accesses the slot of a present key.
     * @param key A present key
     * @return the value
     * @attention Unchecked: the key must be present.
     */
    constexpr const T& valueAt(K key) const noexcept { return slots_[key_set_type::indexOf(key)].value; }

    /**
     * @brief Constructs the value of an absent key and marks the key present.
     * @details Throws std::out_of_range if the key is not storable. If construction throws, the key stays absent.
     * @param key The key
     * @param args Arguments for the value
     * @return the new entry
     * @attention The key must be absent; this is not checked.
     */
    template <typename... Args> constexpr iterator construct(K key, Args&&... args) {
        if (!key_set_type::inRange(key)) {
            throw std::out_of_range("EnumMap: key out of range");
        }
        std::construct_at(&slots_[key_set_type::indexOf(key)].value, std::forward<Args>(args)...);
        return iterator(this, present_.insert(key).first);
    }

    /**
     * @brief Destroys the value of a present key and marks the key absent.
     * @param key A present key
     * @attention Unchecked: the key must be present.
     */
    constexpr void destroy(K key) noexcept {
        std::destroy_at(&slots_[key_set_type::indexOf(key)].value);
        present_.erase(key);
    }

    /**
     * @brief Copies or moves every entry of another map into this one.
     * @details The values of an rvalue source are moved from, but its keys stay present.
     * @param other The source; moved from if an rvalue
     * @attention None of the keys of other may be present here.
     */
    template <typename TOther> constexpr void takeFrom(TOther&& other) {
        for (const K key : other.present_) {
            if constexpr (std::is_lvalue_reference_v<TOther>) {
                construct(key, other.valueAt(key));
            } else {
                construct(key, std::move(other.valueAt(key)));
            }
        }
    }

    std::array<Slot, key_set_type::Count> slots_;
    key_set_type present_;
};

} // namespace enums
