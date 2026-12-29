#include <benchmark/benchmark.h>

#include <stdint.h>
#include <string>
#include <string_view>

#include "jvm.h"

namespace {
constexpr size_t TextLength = 1024;

template <typename Call> void codePointAt(benchmark::State& state, Call call) {
    const std::string text = randomText(TextLength);
    const auto positions = randomValues(TextLength);
    const jwrap::Object string{std::string_view(text)};

    size_t index = 0;
    for (auto _ : state) {
        const int32_t position = positions[index];
        index = (index + 1) & (ValueCount - 1);

        if (call(string, position) != text[position]) {
            state.SkipWithError("The call returned the wrong value");
            break;
        }
    }

    state.SetItemsProcessed(state.iterations());
}

void instanceCall(benchmark::State& state) {
    runJava(state, [&] {
        const auto method = jwrap::Class::forName("java/lang/String").getMethod<int32_t, int32_t>("codePointAt");

        codePointAt(state,
                    [&](const jwrap::Object& string, int32_t position) { return string.invoke(method, position); });
    });
}

void instanceCallByName(benchmark::State& state) {
    runJava(state, [&] {
        codePointAt(state, [](const jwrap::Object& string, int32_t position) {
            return string.invoke<int32_t, int32_t>("codePointAt", position);
        });
    });
}

void rawInstanceCall(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/String");
        jmethodID method = env->GetMethodID(static_cast<jclass>(static_cast<jobject>(clazz)), "codePointAt", "(I)I");
        if (method == nullptr) {
            state.SkipWithError("Setup failed");
            return;
        }

        codePointAt(state, [&](const jwrap::Object& string, int32_t position) {
            jvalue argument;
            argument.i = position;
            const jint result = env->CallIntMethodA(static_cast<jobject>(string), method, &argument);
            return env->ExceptionCheck() ? -1 : result;
        });
    });
}

template <typename Call> void max(benchmark::State& state, Call call) {
    const auto values = randomValues(1000000);

    size_t index = 0;
    for (auto _ : state) {
        const int32_t lhs = values[index];
        const int32_t rhs = values[(index + 1) & (ValueCount - 1)];
        index = (index + 1) & (ValueCount - 1);

        if (call(lhs, rhs) != (lhs > rhs ? lhs : rhs)) {
            state.SkipWithError("The call returned the wrong value");
            break;
        }
    }

    state.SetItemsProcessed(state.iterations());
}

void staticCall(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/Math");
        const auto method = clazz.getStaticMethod<int32_t, int32_t, int32_t>("max");

        max(state, [&](int32_t lhs, int32_t rhs) { return clazz.invokeStatic(method, lhs, rhs); });
    });
}

void rawStaticCall(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/Math");
        const auto handle = static_cast<jclass>(static_cast<jobject>(clazz));
        jmethodID method = env->GetStaticMethodID(handle, "max", "(II)I");
        if (method == nullptr) {
            state.SkipWithError("Setup failed");
            return;
        }

        max(state, [&](int32_t lhs, int32_t rhs) {
            jvalue arguments[2];
            arguments[0].i = lhs;
            arguments[1].i = rhs;
            const jint result = env->CallStaticIntMethodA(handle, method, arguments);
            return env->ExceptionCheck() ? -1 : result;
        });
    });
}

template <typename Call> void concat(benchmark::State& state, Call call) {
    const std::string text = randomText(state.range(0));
    const jwrap::Object empty{std::string_view("")};

    for (auto _ : state) {
        std::string_view argument = text;
        benchmark::DoNotOptimize(argument);

        const std::string result = call(empty, argument);
        if (result != text) {
            state.SkipWithError("The call returned the wrong value");
            break;
        }
    }

    state.SetItemsProcessed(state.iterations());
    state.SetBytesProcessed(state.iterations() * state.range(0));
}

void stringCall(benchmark::State& state) {
    runJava(state, [&] {
        const auto method =
            jwrap::Class::forName("java/lang/String").getMethod<std::string, std::string_view>("concat");

        concat(state, [&](const jwrap::Object& string, const std::string_view& argument) {
            return string.invoke(method, argument);
        });
    });
}

void rawStringCall(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/String");
        jmethodID method = env->GetMethodID(static_cast<jclass>(static_cast<jobject>(clazz)), "concat",
                                            "(Ljava/lang/String;)Ljava/lang/String;");
        if (method == nullptr) {
            state.SkipWithError("Setup failed");
            return;
        }

        concat(state, [&](const jwrap::Object& string, const std::string_view& argument) {
            jvalue value;
            value.l = env->NewStringUTF(argument.data());
            const auto result =
                static_cast<jstring>(env->CallObjectMethodA(static_cast<jobject>(string), method, &value));
            env->DeleteLocalRef(value.l);
            if (env->ExceptionCheck()) {
                return std::string();
            }

            const char* chars = env->GetStringUTFChars(result, nullptr);
            std::string copy = chars;
            env->ReleaseStringUTFChars(result, chars);
            env->DeleteLocalRef(result);
            return copy;
        });
    });
}

struct Stream {
    jwrap::Class clazz = jwrap::Class::forName("java/io/ByteArrayOutputStream");
    jwrap::Object object = clazz.newInstance();
    jwrap::FieldId<int32_t> count = clazz.getField<int32_t>("count");
};

template <typename Get> void getCount(benchmark::State& state, const Stream& stream, Get get) {
    const int32_t value = randomValues(1000000, 1).front();
    stream.object.set(stream.count, value);

    for (auto _ : state) {
        if (get() != value) {
            state.SkipWithError("The wrong value was read");
            break;
        }
    }

    state.SetItemsProcessed(state.iterations());
}

template <typename Set> void setCount(benchmark::State& state, const Stream& stream, Set set) {
    const auto values = randomValues(1000000);

    size_t index = 0;
    int32_t last = 0;
    for (auto _ : state) {
        last = values[index];
        index = (index + 1) & (ValueCount - 1);
        if (!set(last)) {
            state.SkipWithError("The field could not be written");
            break;
        }
    }

    if (stream.object.invoke<int32_t>("size") != last) {
        state.SkipWithError("The field was not written");
    }
    state.SetItemsProcessed(state.iterations());
}

void getFieldValue(benchmark::State& state) {
    runJava(state, [&] {
        const Stream stream;
        getCount(state, stream, [&] { return stream.object.get(stream.count); });
    });
}

void rawGetIntField(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const Stream stream;
        getCount(state, stream, [&] {
            const jint result = env->GetIntField(static_cast<jobject>(stream.object), stream.count);
            return env->ExceptionCheck() ? -1 : result;
        });
    });
}

void setFieldValue(benchmark::State& state) {
    runJava(state, [&] {
        const Stream stream;
        setCount(state, stream, [&](int32_t value) {
            stream.object.set(stream.count, value);
            return true;
        });
    });
}

void rawSetIntField(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const Stream stream;
        setCount(state, stream, [&](int32_t value) {
            env->SetIntField(static_cast<jobject>(stream.object), stream.count, value);
            return !env->ExceptionCheck();
        });
    });
}

template <typename Create> void construct(benchmark::State& state, const jwrap::Class& clazz, Create create) {
    for (auto _ : state) {
        jwrap::Object object = create();
        if (static_cast<jobject>(object) == nullptr) {
            state.SkipWithError("No instance was created");
            break;
        }
        benchmark::DoNotOptimize(object);
    }

    if (create().getClass() != clazz) {
        state.SkipWithError("The instance has the wrong class");
    }
    state.SetItemsProcessed(state.iterations());
}

void newInstance(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/Object");
        const auto constructor = clazz.getMethod<void>("<init>");
        construct(state, clazz, [&] { return clazz.newInstance(constructor); });
    });
}

void newInstanceByArguments(benchmark::State& state) {
    runJava(state, [&] {
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/Object");
        construct(state, clazz, [&] { return clazz.newInstance(); });
    });
}

void rawNewObject(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const jwrap::Class clazz = jwrap::Class::forName("java/lang/Object");
        const auto handle = static_cast<jclass>(static_cast<jobject>(clazz));
        jmethodID constructor = env->GetMethodID(handle, "<init>", "()V");
        if (constructor == nullptr) {
            state.SkipWithError("Setup failed");
            return;
        }

        for (auto _ : state) {
            jobject object = env->NewObjectA(handle, constructor, nullptr);
            if (object == nullptr || env->ExceptionCheck()) {
                state.SkipWithError("NewObject failed");
                break;
            }
            benchmark::DoNotOptimize(object);
            env->DeleteLocalRef(object);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

BENCHMARK(instanceCall)->Apply(jvmBenchmark);
BENCHMARK(instanceCallByName)->Apply(jvmBenchmark);
BENCHMARK(rawInstanceCall)->Apply(jvmBenchmark);
BENCHMARK(staticCall)->Apply(jvmBenchmark);
BENCHMARK(rawStaticCall)->Apply(jvmBenchmark);
BENCHMARK(stringCall)->Apply(jvmBenchmark)->Arg(8)->Arg(64)->Arg(1024);
BENCHMARK(rawStringCall)->Apply(jvmBenchmark)->Arg(8)->Arg(64)->Arg(1024);
BENCHMARK(getFieldValue)->Apply(jvmBenchmark);
BENCHMARK(rawGetIntField)->Apply(jvmBenchmark);
BENCHMARK(setFieldValue)->Apply(jvmBenchmark);
BENCHMARK(rawSetIntField)->Apply(jvmBenchmark);
BENCHMARK(newInstance)->Apply(jvmBenchmark);
BENCHMARK(newInstanceByArguments)->Apply(jvmBenchmark);
BENCHMARK(rawNewObject)->Apply(jvmBenchmark);
} // namespace
