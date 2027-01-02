#pragma once

/**
 * @brief Counts constructions and destructions, and can be told to throw.
 */
struct Tracked {
    /** @brief Objects constructed and not yet destroyed, since reset(). */
    static inline int alive = 0;
    /** @brief Constructions since reset(). */
    static inline int constructed = 0;
    /** @brief Destructions since reset(). */
    static inline int destroyed = 0;
    /** @brief Constructions left before one throws; negative to never throw. */
    static inline int throwAfter = -1;

    /** @brief The held value. */
    int value = 0;

    /**
     * @brief Resets all counters.
     */
    static void reset();

    /**
     * @brief Throws when the countdown is reached, otherwise counts a construction.
     */
    static void count();

    /**
     * @brief Constructs a zero.
     */
    Tracked() { count(); }

    /**
     * @brief Constructs a value.
     * @param value The value
     */
    explicit Tracked(int value) : value(value) { count(); }

    /**
     * @brief Copies.
     * @param other The source
     */
    Tracked(const Tracked& other) : value(other.value) { count(); }

    /**
     * @brief Moves.
     * @param other The source
     */
    Tracked(Tracked&& other) : value(other.value) { count(); }

    Tracked& operator=(const Tracked&) = default;

    /**
     * @brief Counts the destruction.
     */
    ~Tracked();

    bool operator==(const Tracked&) const = default;
};
