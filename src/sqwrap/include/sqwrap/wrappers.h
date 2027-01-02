#pragma once

#include <assert.h>
#include <memory>
#include <optional>
#include <stdint.h>
#include <string>
#include <string_view>

#include <squirrel.h>

#include "format_util.h"
#include "null_terminated_string.h"
#include "sqwrap/basic_types.h"
#include "sqwrap/traits.h"
#include "timer.h"

namespace sqwrap {

constexpr static HSQOBJECT NullObject = {OT_NULL, {.pUserPointer = nullptr}};

class ScopedVm final {
  private:
    static inline thread_local HSQUIRRELVM current = nullptr;
    HSQUIRRELVM old;

#ifndef NDEBUG
    int64_t expectedStackTop = 0;
#endif

  public:
    ScopedVm(HSQUIRRELVM vm, [[maybe_unused]] int64_t expectedStackOffset = 0) : old(current) {
        current = vm;

#ifndef NDEBUG
        expectedStackTop = sq_gettop(vm) + expectedStackOffset;
#endif
    }

    ~ScopedVm() {
#ifndef NDEBUG
        int64_t stackTop = sq_gettop(current);
        assert(stackTop == expectedStackTop);
#endif

        current = old;
    }

    static HSQUIRRELVM get() { return current; }

    template <typename F> static auto invoke(Vm& vm, F&& op);
    template <typename F> static auto invoke(const std::shared_ptr<Vm>& vm, F&& op);
    template <typename F> static auto invoke(const std::weak_ptr<Vm>& vm, F&& op);
};

class Object {
  private:
    HSQOBJECT object = NullObject;

  public:
    Object() = default;
    Object(const Object& other) : object(other.object) { addRef(); }
    Object(Object&& other) : object(std::move(other.object)) { other.object = NullObject; }
    Object(const HSQOBJECT& object) : object(object) { addRef(); }
    Object(HSQOBJECT&& object) : object(std::move(object)) { addRef(); }

    explicit Object(bool value) {
        object._type = OT_BOOL;
        object._unVal.nInteger = value;
    }

    explicit Object(int64_t value) {
        object._type = OT_INTEGER;
        object._unVal.nInteger = value;
    }

    explicit Object(float value) {
        object._type = OT_FLOAT;
        object._unVal.fFloat = value;
    }

    template <typename T>
        requires(std::is_integral_v<T> && sizeof(T) < sizeof(int64_t))
    explicit Object(T value) : Object(static_cast<int64_t>(value)) {}

    template <typename T>
        requires(std::is_enum_v<T> && sizeof(T) <= sizeof(int64_t))
    explicit Object(T value) : Object(static_cast<int64_t>(value)) {}

    ~Object() { release(); }

    const HSQOBJECT& handle() const { return object; }
    operator HSQOBJECT() const { return object; }
    operator const HSQOBJECT&() const { return object; }

    template <typename T> std::optional<T> value() const;

    Object& operator=(const Object& rhs) {
        release();
        object = rhs.object;
        addRef();
        return *this;
    }

    Object& operator=(Object&& rhs) {
        release();
        object = std::move(rhs.object);
        rhs.object = NullObject;
        return *this;
    }

    Object& operator=(const HSQOBJECT& rhs) {
        release();
        object = rhs;
        addRef();
        return *this;
    }

    Object& operator=(HSQOBJECT&& rhs) {
        release();
        object = std::move(rhs);
        addRef();
        rhs = sqwrap::NullObject;
        return *this;
    }

    friend bool operator==(const Object& lhs, const Object& rhs) {
        return lhs.object._unVal.raw == rhs.object._unVal.raw && lhs.object._type == rhs.object._type;
    }

    friend bool operator==(const Object& lhs, const HSQOBJECT& rhs) {
        return lhs.object._unVal.raw == rhs._unVal.raw && lhs.object._type == rhs._type;
    }

    friend bool operator==(const HSQOBJECT& lhs, const Object& rhs) {
        return lhs._unVal.raw == rhs.object._unVal.raw && lhs._type == rhs.object._type;
    }

  private:
    void addRef() {
        if (!sq_isnull(object)) {
            sq_addref(ScopedVm::get(), &object);
        }
    }

    void release() {
        if (!sq_isnull(object)) {
            sq_release(ScopedVm::get(), &object);
        }
    }
};

std::string toString(const HSQOBJECT& v);

inline std::string toString(const Object& v) {
    return toString(v.handle());
}

namespace detail {

struct DeadlockTimerData {
    std::chrono::milliseconds nextWarning = std::chrono::milliseconds(100);
};

/** @brief Timer of a script execution, holding when to warn about it next. */
using DeadlockTimer = util::ScopedTimer<DeadlockTimerData>;

class StackRestore final {
  private:
    int64_t initialStackTop;

  public:
    StackRestore() : initialStackTop(sq_gettop(ScopedVm::get())) {}
    ~StackRestore() { sq_settop(ScopedVm::get(), initialStackTop); }
};

enum class Conversion {
    SameType,
    Implicit,
    Impossible,
};

template <typename T, typename = void> struct TypeHandler;

template <typename T, typename = void> struct has_type_handler : std::false_type {};
template <typename T> struct has_type_handler<T, std::void_t<typename TypeHandler<T>::value_type>> : std::true_type {};
template <typename T> constexpr bool has_type_handler_v = has_type_handler<T>::value;

template <typename T> struct TypeHandlerReferenceConvert {
    template <typename X>
        requires(std::is_reference_v<X> && std::is_same_v<std::decay_t<X>, std::decay_t<T>>)
    static constexpr decltype(auto) convert(X&& value) {
        return std::forward<X>(value);
    }
};

template <typename T>
struct TypeHandler<
    T, std::enable_if_t<has_type_handler_v<std::decay_t<T>> && std::extent_v<std::remove_reference_t<T>> == 0>>
    : TypeHandler<std::decay_t<T>> {};

template <> struct TypeHandler<bool> {
    using value_type = bool;

    static std::optional<value_type> get(int64_t index) {
        SQBool value;
        if (SQ_FAILED(sq_getbool(ScopedVm::get(), index, &value))) {
            return {};
        }
        return {static_cast<value_type>(value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) != OT_BOOL) {
            return {};
        }
        return {static_cast<value_type>(object._unVal.nInteger)};
    }

    static void push(value_type value) { sq_pushbool(ScopedVm::get(), value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_BOOL: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }

    static constexpr value_type convert(value_type value) { return value; }
};

template <> struct TypeHandler<float> {
    using value_type = float;

    static std::optional<value_type> get(int64_t index) {
        SQFloat value;
        if (SQ_FAILED(sq_getfloat(ScopedVm::get(), index, &value))) {
            return {};
        }
        return {std::move(value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) == OT_FLOAT) {
            return {object._unVal.fFloat};
        }

        if (sq_type(object) == OT_INTEGER || sq_type(object) == OT_BOOL) {
            return {static_cast<float>(object._unVal.nInteger)};
        }

        return {};
    }

    static void push(value_type value) { sq_pushfloat(ScopedVm::get(), value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_FLOAT: return Conversion::SameType;
        case OT_BOOL:
        case OT_INTEGER: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }

    static constexpr value_type convert(value_type value) { return value; }
};

template <> struct TypeHandler<int64_t> {
    using value_type = int64_t;

    static std::optional<value_type> get(int64_t index) {
        SQInteger value;
        if (SQ_FAILED(sq_getinteger(ScopedVm::get(), index, &value))) {
            return {};
        }
        return {std::move(value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) != OT_INTEGER && sq_type(object) != OT_BOOL) {
            return {};
        }
        return {object._unVal.nInteger};
    }

    static void push(value_type value) { sq_pushinteger(ScopedVm::get(), value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_INTEGER: return Conversion::SameType;
        case OT_BOOL: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }

    static constexpr value_type convert(value_type value) { return value; }
};

template <> struct TypeHandler<std::nullptr_t> {
    using value_type = std::nullptr_t;

    static std::optional<value_type> get(int64_t index) {
        if (sq_gettype(ScopedVm::get(), index) != OT_NULL) {
            return {};
        }

        return {nullptr};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) != OT_NULL) {
            return {};
        }
        return {nullptr};
    }

    static void push(value_type) { sq_pushnull(ScopedVm::get()); }

    static constexpr value_type convert(value_type value) { return value; }
};

template <> struct TypeHandler<std::string_view> : TypeHandlerReferenceConvert<std::string_view> {
    using value_type = std::string_view;

    static std::optional<value_type> get(int64_t index) {
        const SQChar* data;
        SQInteger size;
        if (SQ_FAILED(sq_getstringandsize(ScopedVm::get(), index, &data, &size))) {
            return {};
        }
        return {value_type(data, size)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) != OT_STRING) {
            return {};
        }

        StackRestore stackRestore;
        sq_pushobject(ScopedVm::get(), object);
        return get(-1);
    }

    static void push(const value_type& value) { sq_pushstring(ScopedVm::get(), value.data(), value.size()); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_STRING: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }
};

template <> struct TypeHandler<std::string> : TypeHandlerReferenceConvert<std::string> {
    using value_type = std::string;

    static std::optional<value_type> get(int64_t index) {
        return TypeHandler<std::string_view>::get(index).transform(
            [](const std::string_view& value) { return value_type(value); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        return TypeHandler<std::string_view>::get(object).transform(
            [](const std::string_view& value) { return value_type(value); });
    }

    static void push(const value_type& value) { TypeHandler<std::string_view>::push(value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_STRING: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }
};

template <> struct TypeHandler<str::NullTerminatedString> : TypeHandlerReferenceConvert<str::NullTerminatedString> {
    using value_type = str::NullTerminatedString;

    static std::optional<value_type> get(int64_t index) {
        return TypeHandler<std::string_view>::get(index).transform(
            [](const std::string_view& value) { return value_type(value); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        return TypeHandler<std::string_view>::get(object).transform(
            [](const std::string_view& value) { return value_type(value); });
    }

    static void push(const value_type& value) { TypeHandler<std::string_view>::push(value.get()); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_STRING: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }
};

template <> struct TypeHandler<const char*> {
    using value_type = const char*;

    static std::optional<value_type> get(int64_t index) {
        if (sq_gettype(ScopedVm::get(), index) == OT_NULL) {
            return {nullptr};
        }

        const SQChar* data;
        SQInteger size;
        if (SQ_FAILED(sq_getstringandsize(ScopedVm::get(), index, &data, &size))) {
            return {};
        }
        return {data};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) == OT_NULL) {
            return {nullptr};
        }

        if (sq_type(object) != OT_STRING) {
            return {};
        }

        StackRestore stackRestore;
        sq_pushobject(ScopedVm::get(), object);
        return get(-1);
    }

    static void push(const value_type& value) { TypeHandler<std::string_view>::push(value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_NULL: return Conversion::Implicit;
        case OT_STRING: return Conversion::SameType;
        default: return Conversion::Impossible;
        }
    }

    static constexpr value_type convert(value_type value) { return value; }
};

template <> struct TypeHandler<UserPointer> : TypeHandlerReferenceConvert<UserPointer> {
    using value_type = UserPointer;

    static std::optional<value_type> get(int64_t index) {
        void* value;
        if (SQ_FAILED(sq_getuserpointer(ScopedVm::get(), index, &value))) {
            if (sq_gettype(ScopedVm::get(), index) == OT_NULL) {
                return {value_type()};
            }
            return {};
        }
        return {value_type(value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        if (sq_type(object) == OT_NULL) {
            return {value_type()};
        }

        if (sq_type(object) != OT_USERPOINTER) {
            return {};
        }
        return {value_type(object._unVal.pUserPointer)};
    }

    static void push(value_type value) { sq_pushuserpointer(ScopedVm::get(), value); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_USERPOINTER: return Conversion::SameType;
        case OT_NULL: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }
};

template <> struct TypeHandler<HSQOBJECT> : TypeHandlerReferenceConvert<HSQOBJECT> {
    using value_type = HSQOBJECT;

    static std::optional<value_type> get(int64_t index) {
        HSQOBJECT value;
        sq_resetobject(&value);
        if (SQ_FAILED(sq_getstackobj(ScopedVm::get(), index, &value))) {
            return {};
        }
        return {std::move(value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) { return {object}; }

    static void push(const value_type& value) { sq_pushobject(ScopedVm::get(), value); }

    static constexpr Conversion conversion([[maybe_unused]] HSQUIRRELVM vm, [[maybe_unused]] int64_t idx) {
        return Conversion::Implicit;
    }
};

template <> struct TypeHandler<Object> : TypeHandlerReferenceConvert<Object> {
    using value_type = Object;

    static std::optional<value_type> get(int64_t index) {
        return TypeHandler<HSQOBJECT>::get(index).transform([](const HSQOBJECT& value) { return value_type(value); });
    }

    static std::optional<value_type> get(const HSQOBJECT& object) { return {object}; }

    static void push(const value_type& value) { TypeHandler<HSQOBJECT>::push(value); }

    static constexpr Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        return TypeHandler<HSQOBJECT>::conversion(vm, idx);
    }
};

template <> struct TypeHandler<SlotObject> : TypeHandlerReferenceConvert<SlotObject> {
    using value_type = SlotObject;

    static std::optional<value_type> get(int64_t index);
    static std::optional<value_type> get(const HSQOBJECT& object);
    static void push(const value_type& value);

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_ARRAY:
        case OT_CLASS:
        case OT_INSTANCE:
        case OT_TABLE: return Conversion::SameType;
        case OT_NULL: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }
};

template <typename T>
    requires(std::is_integral_v<T> && sizeof(T) < sizeof(int64_t))
struct TypeHandler<T> {
    using value_type = T;

    static constexpr int64_t min = static_cast<int64_t>(std::numeric_limits<T>::min());
    static constexpr int64_t max = static_cast<int64_t>(std::numeric_limits<T>::max());

    static std::optional<value_type> get(int64_t index) {
        std::optional<int64_t> value = TypeHandler<int64_t>::get(index);
        if (!value.has_value()) {
            return {};
        }

        if (*value < min || *value > max) {
            return {};
        }

        return {static_cast<T>(*value)};
    }

    static std::optional<value_type> get(const HSQOBJECT& object) {
        std::optional<int64_t> value = TypeHandler<int64_t>::get(object);
        if (!value.has_value()) {
            return {};
        }

        if (*value < min || *value > max) {
            return {};
        }

        return {static_cast<T>(*value)};
    }

    static void push(value_type value) { TypeHandler<int64_t>::push(static_cast<int64_t>(value)); }

    static Conversion conversion(HSQUIRRELVM vm, int64_t idx) {
        switch (sq_gettype(vm, idx)) {
        case OT_INTEGER: {
            SQInteger value;
            if (SQ_FAILED(sq_getinteger(vm, idx, &value))) {
                return Conversion::Impossible;
            }

            if (value < min || value > max) {
                return Conversion::Impossible;
            }

            return Conversion::Implicit;
        }
        case OT_BOOL: return Conversion::Implicit;
        default: return Conversion::Impossible;
        }
    }

    static constexpr value_type convert(value_type value) { return value; }
};

static_assert(sqwrap::detail::has_type_handler_v<int8_t>);
static_assert(sqwrap::detail::has_type_handler_v<uint8_t>);
static_assert(sqwrap::detail::has_type_handler_v<int16_t>);
static_assert(sqwrap::detail::has_type_handler_v<uint16_t>);
static_assert(sqwrap::detail::has_type_handler_v<int32_t>);
static_assert(sqwrap::detail::has_type_handler_v<uint32_t>);
static_assert(sqwrap::detail::has_type_handler_v<char>);
static_assert(sqwrap::detail::has_type_handler_v<unsigned char>);
static_assert(sqwrap::detail::has_type_handler_v<short>);
static_assert(sqwrap::detail::has_type_handler_v<unsigned short>);
static_assert(sqwrap::detail::has_type_handler_v<int>);
static_assert(sqwrap::detail::has_type_handler_v<unsigned int>);

template <typename T>
    requires(std::is_enum_v<T>)
struct TypeHandler<T> : TypeHandler<std::underlying_type_t<T>> {
    using underlying_type = std::underlying_type_t<T>;

    using TypeHandler<underlying_type>::push;

    template <typename T2 = T>
        requires(std::is_scoped_enum_v<T2>)
    static void push(T value) {
        TypeHandler<underlying_type>::push(static_cast<underlying_type>(value));
    }

    static constexpr T convert(underlying_type value) { return static_cast<T>(value); }
};

template <size_t N> struct TypeHandler<const char (&)[N]> : TypeHandler<std::string_view> {};

template <typename T> using type_handler_value_t = typename TypeHandler<T>::value_type;

template <typename T> struct type_handler_value_tuple;
template <typename... TArgs> struct type_handler_value_tuple<std::tuple<TArgs...>> {
    using type = std::tuple<type_handler_value_t<TArgs>...>;
};
template <typename T> using type_handler_value_tuple_t = typename type_handler_value_tuple<T>::type;

template <typename T, typename... TArgs> int64_t push(T&& value, TArgs&&... args) {
    TypeHandler<T>::push(std::forward<T>(value));

    if constexpr (sizeof...(TArgs) > 0) {
        return 1 + push(std::forward<TArgs>(args)...);
    } else {
        return 1;
    }
}

template <typename T> void setupDestructor(HSQUIRRELVM vm, int64_t index) {
    if constexpr (!std::is_trivially_destructible_v<T>) {
        sq_setreleasehook(vm, index, [](SQUserPointer ptr, SQInteger size) -> SQInteger {
            static_cast<T*>(ptr)->~T();
            return SQ_OK;
        });
    }
}

template <typename T, typename... TArgs> T* pushNew(TArgs&&... args) {
    HSQUIRRELVM vm = ScopedVm::get();

    SQUserPointer ptr = sq_newuserdata(vm, sizeof(T));
    if (ptr == nullptr) {
        return nullptr;
    }

    T* obj = new (ptr) T(std::forward<TArgs>(args)...);

    setupDestructor<T>(vm, -1);

    return obj;
}

inline void pop(int64_t count) {
    sq_pop(ScopedVm::get(), count);
}

inline void remove(int64_t index) {
    sq_remove(ScopedVm::get(), index);
}

inline std::string_view getTypeName(const std::type_info& typeInfo) {
    std::string_view name = typeInfo.name();

    if (name.starts_with("class ")) {
        return name.substr(6);
    } else if (name.starts_with("struct ")) {
        return name.substr(7);
    } else if (name.starts_with("enum ")) {
        return name.substr(5);
    } else if (name.starts_with("enum class ")) {
        return name.substr(11);
    }

    return name;
}

inline std::string_view getTypeName(int64_t idx) {
    static thread_local fmt::memory_buffer buf;
    buf.resize(0);

    SQObjectType type = sq_gettype(ScopedVm::get(), idx);

    switch (type) {
    case OT_NULL: return "null";
    case OT_INTEGER: return "integer";
    case OT_FLOAT: return "float";
    case OT_BOOL: return "bool";
    case OT_STRING: return "string";
    case OT_TABLE: return "table";
    case OT_ARRAY: return "array";
    case OT_GENERATOR: return "generator";
    case OT_USERPOINTER: return "userpointer";
    case OT_THREAD: return "thread";
    case OT_FUNCPROTO: return "function prototype";
    case OT_WEAKREF: return "weak ref";
    case OT_OUTER: return "outer";
    case OT_CLOSURE:
    case OT_NATIVECLOSURE: {
        StackRestore stackRestore;

        switch (type) {
        case OT_CLOSURE: buf.append(std::string_view("closure")); break;
        case OT_NATIVECLOSURE: buf.append(std::string_view("native closure")); break;
        default: assert(false);
        }

        if (SQ_FAILED(sq_getclosurename(ScopedVm::get(), idx))) {
            return {buf.data(), buf.size()};
        }

        auto name = TypeHandler<std::string_view>::get(-1);
        if (!name.has_value()) {
            return {buf.data(), buf.size()};
        }

        buf.append(std::string_view(" "));
        buf.append(*name);

        return {buf.data(), buf.size()};
    }
    case OT_USERDATA:
    case OT_CLASS:
    case OT_INSTANCE: {
        switch (type) {
        case OT_USERDATA: buf.append(std::string_view("userdata")); break;
        case OT_CLASS: buf.append(std::string_view("class")); break;
        case OT_INSTANCE: buf.append(std::string_view("instance")); break;
        default: assert(false);
        }

        SQUserPointer typeTag;
        if (SQ_FAILED(sq_gettypetag(ScopedVm::get(), idx, &typeTag))) {
            return {buf.data(), buf.size()};
        }

        if (typeTag == nullptr) {
            return {buf.data(), buf.size()};
        }

        buf.append(std::string_view(" "));

        std::string_view typeName = getTypeName(*static_cast<std::type_info*>(typeTag));
        buf.append(typeName);

        return {buf.data(), buf.size()};
    }
    default: return "unknown";
    }
}

} // namespace detail
} // namespace sqwrap
