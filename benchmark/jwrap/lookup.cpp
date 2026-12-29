#include <benchmark/benchmark.h>

#include <stdint.h>

#include "jvm.h"

namespace {
void getEnv(benchmark::State& state) {
    runJava(state, [&] {
        for (auto _ : state) {
            JNIEnv* env = jwrap::getEnv();
            benchmark::DoNotOptimize(env);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void rawGetEnv(benchmark::State& state) {
    runJava(state, [&] {
        JavaVM* vm = nullptr;
        if (jwrap::getEnv()->GetJavaVM(&vm) != JNI_OK) {
            state.SkipWithError("Setup failed");
            return;
        }

        for (auto _ : state) {
            void* env = nullptr;
            if (vm->GetEnv(&env, JNI_VERSION_1_6) != JNI_OK) {
                state.SkipWithError("GetEnv failed");
                break;
            }
            benchmark::DoNotOptimize(env);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void forName(benchmark::State& state) {
    runJava(state, [&] {
        for (auto _ : state) {
            jwrap::Class clazz = jwrap::Class::forName("java/lang/String");
            benchmark::DoNotOptimize(clazz);
        }

        if (jwrap::Class::forName("java/lang/String").getName() != "java.lang.String") {
            state.SkipWithError("The wrong class was found");
        }
        state.SetItemsProcessed(state.iterations());
    });
}

void rawFindClass(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();

        for (auto _ : state) {
            jclass clazz = env->FindClass("java/lang/String");
            if (clazz == nullptr || env->ExceptionCheck()) {
                state.SkipWithError("FindClass failed");
                break;
            }
            benchmark::DoNotOptimize(clazz);
            env->DeleteLocalRef(clazz);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void getMethod(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/String");

        for (auto _ : state) {
            auto method = clazz.getMethod<int32_t, int32_t>("codePointAt");
            benchmark::DoNotOptimize(method);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void rawGetMethodID(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/String");
        const auto handle = static_cast<jclass>(static_cast<jobject>(clazz));

        for (auto _ : state) {
            jmethodID method = env->GetMethodID(handle, "codePointAt", "(I)I");
            if (method == nullptr || env->ExceptionCheck()) {
                state.SkipWithError("GetMethodID failed");
                break;
            }
            benchmark::DoNotOptimize(method);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void getField(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Class clazz = jwrap::Class::forName("java/io/ByteArrayOutputStream");

        for (auto _ : state) {
            auto field = clazz.getField<int32_t>("count");
            benchmark::DoNotOptimize(field);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void rawGetFieldID(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/io/ByteArrayOutputStream");
        const auto handle = static_cast<jclass>(static_cast<jobject>(clazz));

        for (auto _ : state) {
            jfieldID field = env->GetFieldID(handle, "count", "I");
            if (field == nullptr || env->ExceptionCheck()) {
                state.SkipWithError("GetFieldID failed");
                break;
            }
            benchmark::DoNotOptimize(field);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

BENCHMARK(getEnv)->Apply(jvmBenchmark);
BENCHMARK(rawGetEnv)->Apply(jvmBenchmark);
BENCHMARK(forName)->Apply(jvmBenchmark);
BENCHMARK(rawFindClass)->Apply(jvmBenchmark);
BENCHMARK(getMethod)->Apply(jvmBenchmark);
BENCHMARK(rawGetMethodID)->Apply(jvmBenchmark);
BENCHMARK(getField)->Apply(jvmBenchmark);
BENCHMARK(rawGetFieldID)->Apply(jvmBenchmark);
} // namespace
