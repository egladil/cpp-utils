#pragma once

#include <memory>
#include <optional>
#include <string_view>

#include <fmt/format.h>
#include <squirrel.h>

#include "private_tag.h"
#include "sqwrap/basic_types.h"
#include "sqwrap/log.h"
#include "sqwrap/table.h"
#include "sqwrap/wrappers.h"

namespace sqwrap {

class Vm final {
  private:
    using SelfReference = std::weak_ptr<Vm>;

  public:
    static constexpr int64_t defaultStackSize = 1024;

    static void setLogCallback(LogCallback callback) { logCallback = callback; }
    static LogCallback getLogCallback() { return logCallback; }

  private:
    static inline LogCallback logCallback = nullptr;

    HSQUIRRELVM vm;
    bool owner;
    std::weak_ptr<Vm> self;

    std::optional<Table> rootTable;

  private:
    void init(const std::shared_ptr<Vm>& ptr);

  public:
    /**
     * @brief Opens a new Squirrel VM owned by this object.
     * @details The tag restricts the constructor to Vm; use create().
     * @param initialStackSize Initial stack size of the VM
     */
    Vm(util::PrivateTag<Vm>, int64_t initialStackSize);

    /**
     * @brief Wraps an existing Squirrel VM without owning it.
     * @details The tag restricts the constructor to Vm; use get().
     * @param vm The VM, without a foreign pointer set
     * @attention The destructor does not close vm.
     */
    Vm(util::PrivateTag<Vm>, HSQUIRRELVM vm);
    ~Vm();

    static std::shared_ptr<Vm> create(int64_t initialStackSize = defaultStackSize);
    static std::shared_ptr<Vm> get(HSQUIRRELVM vm);
    static std::shared_ptr<Vm> getFromScope() { return get(ScopedVm::get()); }

    operator std::weak_ptr<Vm>() const { return self; }
    operator const std::weak_ptr<Vm>&() const { return self; }

    auto useInScope() { return ScopedVm(vm); }

    Table newTable();
    Array newArray(int64_t size);
    Object newString(const std::string_view& str);

    template <typename T>
        requires(std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_enum_v<T> || std::is_same_v<T, bool>)
    HSQOBJECT newValue(T value);

    Table& getRootTable() { return *rootTable; }
    const Table& getRootTable() const { return *rootTable; }

    template <typename T, typename TBase = void> std::optional<Class<T, TBase>> getClass();
    template <typename T, typename TBase = void>
    std::optional<Class<T, TBase>> getOrCreateClass(const std::string_view& name);

    bool execute(const fmt::memory_buffer& buf, const std::string_view& sourceName);
};

} // namespace sqwrap
