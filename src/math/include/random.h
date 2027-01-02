#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <random>
#include <stdexcept>
#include <utility>

namespace math {

/**
 * @brief Builds a discrete distribution from a range of weights.
 * @details Index i is drawn with probability proportional to the i:th weight.
 * @param first Start of the weights, convertible to double
 * @param last End of the weights
 * @return the distribution
 * @attention An empty range gives a distribution that always returns 0, as std::discrete_distribution does.
 * @attention Weights must be non-negative with a positive sum if the range is not empty.
 */
template <typename IntType = int, std::input_iterator InputIt>
std::discrete_distribution<IntType> discreteDistribution(InputIt first, InputIt last);

/**
 * @brief Picks the element whose index a distribution draws.
 * @details Throws std::out_of_range if the collection is empty or the drawn index is outside it; an empty collection
 * draws nothing.
 * @param collection Has std::size and operator[]
 * @param distribution Called with random to get an index
 * @param random The random engine
 * @return what collection[index] returns
 * @attention With a temporary collection the returned reference may dangle.
 */
template <typename TCollection, typename TDistribution, typename TRandom>
decltype(auto) pickRandom(TCollection&& collection, TDistribution&& distribution, TRandom& random);

/**
 * @brief Picks an element with equal probability for each.
 * @details Throws std::out_of_range if the collection is empty. With one element the engine is not used.
 * @param collection Has std::size and operator[]
 * @param random The random engine
 * @return what collection[index] returns
 * @attention With a temporary collection the returned reference may dangle.
 */
template <typename TCollection, std::uniform_random_bit_generator TRandom>
decltype(auto) pickRandom(TCollection&& collection, TRandom& random);

template <typename IntType, std::input_iterator InputIt>
std::discrete_distribution<IntType> discreteDistribution(InputIt first, InputIt last) {
    return std::discrete_distribution<IntType>(first, last);
}

template <typename TCollection, typename TDistribution, typename TRandom>
decltype(auto) pickRandom(TCollection&& collection, TDistribution&& distribution, TRandom& random) {
    const auto size = std::size(collection);
    if (size == 0) {
        throw std::out_of_range("pickRandom: empty collection");
    }
    // A negative index wraps to a huge one and is rejected with the rest.
    const std::size_t index = std::invoke(std::forward<TDistribution>(distribution), random);
    if (index >= static_cast<std::size_t>(size)) {
        throw std::out_of_range("pickRandom: index out of range");
    }
    return std::forward<TCollection>(collection)[index];
}

template <typename TCollection, std::uniform_random_bit_generator TRandom>
decltype(auto) pickRandom(TCollection&& collection, TRandom& random) {
    return pickRandom(
        std::forward<TCollection>(collection),
        [size = static_cast<std::size_t>(std::size(collection))](TRandom& engine) {
            return size == 1 ? std::size_t{0} : std::uniform_int_distribution<std::size_t>(0, size - 1)(engine);
        },
        random);
}

} // namespace math
