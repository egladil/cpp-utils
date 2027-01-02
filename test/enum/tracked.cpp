#include "tracked.h"

#include <stdexcept>

void Tracked::reset() {
    alive = constructed = destroyed = 0;
    throwAfter = -1;
}

void Tracked::count() {
    if (throwAfter == 0) {
        throwAfter = -1;
        throw std::runtime_error("Tracked");
    }
    if (throwAfter > 0) {
        --throwAfter;
    }
    ++alive;
    ++constructed;
}

Tracked::~Tracked() {
    --alive;
    ++destroyed;
}
