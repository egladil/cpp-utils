#include <benchmark/benchmark.h>

#include <stdint.h>
#include <string_view>

#include "jvm.h"

namespace {
template <typename Copy> void reference(benchmark::State& state, jobjectRefType expected, Copy copy) {
    JNIEnv* env = jwrap::getEnv();
    const jwrap::Object string{std::string_view("reference")};

    for (auto _ : state) {
        jwrap::Object result = copy(string);
        if (static_cast<jobject>(result) == nullptr) {
            state.SkipWithError("No reference was created");
            break;
        }
        benchmark::DoNotOptimize(result);
    }

    const jwrap::Object result = copy(string);
    if (result != string || env->GetObjectRefType(static_cast<jobject>(result)) != expected) {
        state.SkipWithError("The reference is wrong");
    }
    state.SetItemsProcessed(state.iterations());
}

void copyObject(benchmark::State& state) {
    runJava(state, [&] {
        reference(state, JNILocalRefType, [](const jwrap::Object& object) { return jwrap::Object(object); });
    });
}

void newLocalRef(benchmark::State& state) {
    runJava(state, [&] {
        reference(state, JNILocalRefType, [](const jwrap::Object& object) { return object.newLocalRef(); });
    });
}

void newGlobalRef(benchmark::State& state) {
    runJava(state, [&] {
        reference(state, JNIGlobalRefType, [](const jwrap::Object& object) { return object.newGlobalRef(); });
    });
}

template <typename Create, typename Delete> void rawReference(benchmark::State& state, Create create, Delete destroy) {
    JNIEnv* env = jwrap::getEnv();
    const jwrap::Object string{std::string_view("reference")};

    for (auto _ : state) {
        jobject result = create(static_cast<jobject>(string));
        if (result == nullptr || env->ExceptionCheck()) {
            state.SkipWithError("No reference was created");
            break;
        }
        benchmark::DoNotOptimize(result);
        destroy(result);
    }

    state.SetItemsProcessed(state.iterations());
}

void rawLocalRef(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        rawReference(
            state, [env](jobject object) { return env->NewLocalRef(object); },
            [env](jobject object) { env->DeleteLocalRef(object); });
    });
}

void rawGlobalRef(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        rawReference(
            state, [env](jobject object) { return env->NewGlobalRef(object); },
            [env](jobject object) { env->DeleteGlobalRef(object); });
    });
}

void javaCast(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Object string{std::string_view("cast")};

        for (auto _ : state) {
            auto result = jwrap::java_cast<decltype("java.lang.CharSequence"_class)>(string);
            if (static_cast<jobject>(result) == nullptr) {
                state.SkipWithError("The cast returned null");
                break;
            }
            benchmark::DoNotOptimize(result);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void failingJavaCast(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Object string{std::string_view("cast")};

        int64_t caught = 0;
        for (auto _ : state) {
            try {
                auto result = jwrap::java_cast<decltype("java.lang.Integer"_class)>(string);
                benchmark::DoNotOptimize(result);
            } catch (const jwrap::CastException&) {
                ++caught;
            }
        }

        if (caught != static_cast<int64_t>(state.iterations())) {
            state.SkipWithError("The cast did not fail");
        }
        state.SetItemsProcessed(state.iterations());
    });
}

BENCHMARK(copyObject)->Apply(jvmBenchmark);
BENCHMARK(newLocalRef)->Apply(jvmBenchmark);
BENCHMARK(rawLocalRef)->Apply(jvmBenchmark);
BENCHMARK(newGlobalRef)->Apply(jvmBenchmark);
BENCHMARK(rawGlobalRef)->Apply(jvmBenchmark);
BENCHMARK(javaCast)->Apply(jvmBenchmark);
BENCHMARK(failingJavaCast)->Apply(jvmBenchmark);
} // namespace
