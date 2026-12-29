#pragma once

#include <benchmark/benchmark.h>

#include <random>
#include <stdint.h>
#include <string>
#include <vector>

#include <jni.h>

#include <javawrap.h>

constexpr uint32_t RandomSeed = 0x5eed;
constexpr size_t ValueCount = 1024;

using jwrap::operator""_class;

inline void startJvm() {
    [[maybe_unused]] static const bool started = (jwrap::createJavaVM({}), true);
}

template <typename Body> void runJava(benchmark::State& state, Body body) {
    try {
        startJvm();
        body();

        JNIEnv* env = jwrap::getEnv();
        if (env->ExceptionCheck()) {
            env->ExceptionDescribe();
            env->ExceptionClear();
            state.SkipWithError("A Java exception is pending");
        }
    } catch (const jwrap::JWrapException& e) {
        state.SkipWithError(e.what());
    }
}

inline void jvmBenchmark(benchmark::Benchmark* benchmark) {
    benchmark->MinWarmUpTime(0.2)->MinTime(0.5);
}

inline std::string randomText(size_t size, uint32_t seed = RandomSeed) {
    std::mt19937 random(seed);

    std::string text(size, ' ');
    for (auto& c : text) {
        c = static_cast<char>('a' + random() % 26);
    }

    return text;
}

inline std::vector<int32_t> randomValues(uint32_t limit, size_t count = ValueCount) {
    std::mt19937 random(RandomSeed);

    std::vector<int32_t> values(count);
    for (auto& value : values) {
        value = static_cast<int32_t>(random() % limit);
    }

    return values;
}
