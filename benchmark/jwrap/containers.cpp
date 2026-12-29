#include <benchmark/benchmark.h>

#include <stdint.h>
#include <string>
#include <string_view>
#include <vector>

#include <javawrap_array.h>
#include <javawrap_collection.h>

#include "jvm.h"

namespace {
using JString = decltype("java.lang.String"_class)::type;

std::vector<int32_t> contents(const jwrap::TypedArray<int32_t>& array) {
    std::vector<int32_t> result(array.size());
    jwrap::getEnv()->GetIntArrayRegion(static_cast<jintArray>(static_cast<jobject>(array)), 0,
                                       static_cast<jsize>(result.size()), reinterpret_cast<jint*>(result.data()));
    return result;
}

void arrayCreate(benchmark::State& state) {
    runJava(state, [&] {
        const auto data = randomValues(1000000, state.range(0));

        for (auto _ : state) {
            jwrap::TypedArray<int32_t> array(data.data(), data.size());
            if (static_cast<jobject>(array) == nullptr) {
                state.SkipWithError("No array was created");
                break;
            }
            benchmark::DoNotOptimize(array);
        }

        if (contents(jwrap::TypedArray<int32_t>(data.data(), data.size())) != data) {
            state.SkipWithError("The array has the wrong contents");
        }
        state.SetBytesProcessed(state.iterations() * data.size() * sizeof(int32_t));
    });
}

void rawArrayCreate(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        const auto data = randomValues(1000000, state.range(0));
        const auto size = static_cast<jsize>(data.size());

        for (auto _ : state) {
            jintArray array = env->NewIntArray(size);
            if (array == nullptr) {
                state.SkipWithError("No array was created");
                break;
            }
            env->SetIntArrayRegion(array, 0, size, reinterpret_cast<const jint*>(data.data()));
            benchmark::DoNotOptimize(array);
            env->DeleteLocalRef(array);
        }

        state.SetBytesProcessed(state.iterations() * data.size() * sizeof(int32_t));
    });
}

constexpr size_t ElementCount = 4096;

template <typename Get> void readElements(benchmark::State& state, Get get) {
    const auto data = randomValues(1000000, ElementCount);
    const auto positions = randomValues(ElementCount);
    jwrap::TypedArray<int32_t> array(data.data(), data.size());

    size_t index = 0;
    for (auto _ : state) {
        const int32_t position = positions[index];
        index = (index + 1) & (ValueCount - 1);

        if (get(array, position) != data[position]) {
            state.SkipWithError("The wrong value was read");
            break;
        }
    }

    state.SetItemsProcessed(state.iterations());
}

template <typename Set> void writeElements(benchmark::State& state, Set set) {
    std::vector<int32_t> expected(ElementCount);
    const auto positions = randomValues(ElementCount);
    jwrap::TypedArray<int32_t> array(expected.data(), expected.size());

    size_t index = 0;
    int32_t value = 0;
    for (auto _ : state) {
        set(array, positions[index], ++value);
        index = (index + 1) & (ValueCount - 1);
    }

    for (int64_t i = 0; i < value; ++i) {
        expected[positions[i & (ValueCount - 1)]] = static_cast<int32_t>(i + 1);
    }
    if (contents(array) != expected) {
        state.SkipWithError("The array has the wrong contents");
    }
    state.SetItemsProcessed(state.iterations());
}

void arrayRead(benchmark::State& state) {
    runJava(state, [&] {
        readElements(state, [](const jwrap::TypedArray<int32_t>& array, size_t position) {
            return static_cast<int32_t>(array[position]);
        });
    });
}

void rawArrayRead(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        readElements(state, [env](const jwrap::TypedArray<int32_t>& array, size_t position) {
            jint result = -1;
            env->GetIntArrayRegion(static_cast<jintArray>(static_cast<jobject>(array)), static_cast<jsize>(position), 1,
                                   &result);
            return result;
        });
    });
}

void arrayWrite(benchmark::State& state) {
    runJava(state, [&] {
        writeElements(
            state, [](jwrap::TypedArray<int32_t>& array, size_t position, int32_t value) { array[position] = value; });
    });
}

void rawArrayWrite(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        writeElements(state, [env](jwrap::TypedArray<int32_t>& array, size_t position, int32_t value) {
            const jint element = value;
            env->SetIntArrayRegion(static_cast<jintArray>(static_cast<jobject>(array)), static_cast<jsize>(position), 1,
                                   &element);
        });
    });
}

void arrayFill(benchmark::State& state) {
    runJava(state, [&] {
        jwrap::TypedArray<int32_t> array(static_cast<size_t>(state.range(0)));

        int32_t value = 0;
        for (auto _ : state) {
            array.fill(++value);
        }

        if (contents(array) != std::vector<int32_t>(array.size(), value)) {
            state.SkipWithError("The array was not filled");
        }
        state.SetBytesProcessed(state.iterations() * array.size() * sizeof(int32_t));
    });
}

void arrayRangeFor(benchmark::State& state) {
    runJava(state, [&] {
        const auto data = randomValues(1000000, state.range(0));
        const jwrap::TypedArray<int32_t> array(data.data(), data.size());

        int64_t expected = 0;
        for (int32_t value : data) {
            expected += value;
        }

        for (auto _ : state) {
            int64_t sum = 0;
            for (int32_t value : array) {
                sum += value;
            }
            if (sum != expected) {
                state.SkipWithError("The wrong values were read");
                break;
            }
        }

        state.SetItemsProcessed(state.iterations() * data.size());
    });
}

JString makeString(const std::string_view& text) {
    return JString(jwrap::Object(text));
}

jwrap::List<JString> makeList(size_t size, std::vector<std::string>& texts) {
    auto list = jwrap::makeArrayList<JString>();
    for (size_t i = 0; i < size; ++i) {
        texts.push_back(randomText(8, static_cast<uint32_t>(RandomSeed + i)));
        list.add(makeString(texts.back()));
    }

    return list;
}

void listAdd(benchmark::State& state) {
    runJava(state, [&] {
        auto list = jwrap::makeArrayList<JString>();
        const JString element = makeString("element");

        while (state.KeepRunningBatch(ValueCount)) {
            for (size_t i = 0; i < ValueCount; ++i) {
                list.add(element);
            }
            if (list.size() != static_cast<int32_t>(ValueCount)) {
                state.SkipWithError("The elements were not added");
                break;
            }
            list.clear();
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void listGet(benchmark::State& state) {
    runJava(state, [&] {
        std::vector<std::string> texts;
        const auto list = makeList(ValueCount, texts);
        const auto positions = randomValues(ValueCount);

        size_t index = 0;
        for (auto _ : state) {
            JString element = list.get(positions[index]);
            index = (index + 1) & (ValueCount - 1);

            if (static_cast<jobject>(element) == nullptr) {
                state.SkipWithError("get returned null");
                break;
            }
            benchmark::DoNotOptimize(element);
        }

        for (size_t i = 0; i < texts.size(); ++i) {
            if (list.get(static_cast<int32_t>(i)).toString() != texts[i]) {
                state.SkipWithError("get returned the wrong element");
                break;
            }
        }
        state.SetItemsProcessed(state.iterations());
    });
}

void rawListGet(benchmark::State& state) {
    runJava(state, [&] {
        JNIEnv* env = jwrap::getEnv();
        std::vector<std::string> texts;
        const auto list = makeList(ValueCount, texts);
        const auto positions = randomValues(ValueCount);

        const jwrap::Class clazz = jwrap::Class::forName("java/util/List");
        jmethodID get =
            env->GetMethodID(static_cast<jclass>(static_cast<jobject>(clazz)), "get", "(I)Ljava/lang/Object;");
        if (get == nullptr) {
            state.SkipWithError("Setup failed");
            return;
        }

        size_t index = 0;
        for (auto _ : state) {
            jvalue position;
            position.i = positions[index];
            index = (index + 1) & (ValueCount - 1);

            jobject element = env->CallObjectMethodA(static_cast<jobject>(list), get, &position);
            if (element == nullptr || env->ExceptionCheck()) {
                state.SkipWithError("get failed");
                break;
            }
            benchmark::DoNotOptimize(element);
            env->DeleteLocalRef(element);
        }

        state.SetItemsProcessed(state.iterations());
    });
}

void listIterate(benchmark::State& state) {
    runJava(state, [&] {
        std::vector<std::string> texts;
        auto list = makeList(state.range(0), texts);

        for (auto _ : state) {
            int64_t count = 0;
            for (const auto& element : list) {
                count += static_cast<jobject>(element) != nullptr;
            }
            if (count != state.range(0)) {
                state.SkipWithError("Elements were missed");
                break;
            }
        }

        size_t i = 0;
        for (const auto& element : list) {
            if (i >= texts.size() || element.toString() != texts[i++]) {
                state.SkipWithError("The wrong elements were visited");
                break;
            }
        }
        state.SetItemsProcessed(state.iterations() * state.range(0));
    });
}

BENCHMARK(arrayCreate)->Apply(jvmBenchmark)->RangeMultiplier(16)->Range(16, 64 << 10);
BENCHMARK(rawArrayCreate)->Apply(jvmBenchmark)->RangeMultiplier(16)->Range(16, 64 << 10);
BENCHMARK(arrayRead)->Apply(jvmBenchmark);
BENCHMARK(rawArrayRead)->Apply(jvmBenchmark);
BENCHMARK(arrayWrite)->Apply(jvmBenchmark);
BENCHMARK(rawArrayWrite)->Apply(jvmBenchmark);
BENCHMARK(arrayFill)->Apply(jvmBenchmark)->RangeMultiplier(16)->Range(16, 64 << 10);
BENCHMARK(arrayRangeFor)->Apply(jvmBenchmark)->RangeMultiplier(16)->Range(16, 64 << 10);
BENCHMARK(listAdd)->Apply(jvmBenchmark);
BENCHMARK(listGet)->Apply(jvmBenchmark);
BENCHMARK(rawListGet)->Apply(jvmBenchmark);
BENCHMARK(listIterate)->Apply(jvmBenchmark)->RangeMultiplier(16)->Range(16, 4096);
} // namespace
