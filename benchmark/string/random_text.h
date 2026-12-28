#pragma once

#include <random>
#include <stdint.h>
#include <string>
#include <string_view>

constexpr uint32_t RandomSeed = 0x5eed;

inline std::string randomText(std::mt19937& random, size_t length,
                              std::string_view alphabet = "abcdefghijklmnopqrstuvwxyz") {
    std::string text(length, '\0');
    for (auto& character : text) {
        character = alphabet[random() % alphabet.size()];
    }

    return text;
}
