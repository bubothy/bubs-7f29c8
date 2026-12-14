#include "runtime.h"
#include <memory>
#include <cstdlib>
#include <algorithm>
#include <Luau/Compiler.h>
#include <lua.h>
#include <lualib.h>
namespace rcc {
namespace {
struct Budget { unsigned remaining = 100; bool exhausted = false; };
struct Memory {
    std::size_t used = 0;
    std::size_t peak = 0;
    std::size_t limit = 4 * 1024 * 1024;
    bool denied = false;
};
void* allocate(void* ud, void* ptr, std::size_t oldSize, std::size_t newSize) {
    auto& m = *static_cast<Memory*>(ud);
    if (!ptr) oldSize = 0;
    if (newSize == 0) {
        std::free(ptr);
        m.used -= oldSize;
        return nullptr;
    }
    if (newSize > oldSize && newSize - oldSize > m.limit - m.used) {
        m.denied = true;
        return nullptr;
    }
    void* result = std::realloc(ptr, newSize);
    if (result) {
        m.used = m.used - oldSize + newSize;
        m.peak = std::max(m.peak, m.used);
    }
    return result;
}
void interrupt(lua_State* L, int gc) {
    if (gc >= 0) return;
    auto* budget = static_cast<Budget*>(lua_getthreaddata(L));
    if (budget && budget->remaining == 0) {
        budget->exhausted = true;
        luaL_error(L, "execution budget exceeded");
    }
    if (budget && budget->remaining > 0) --budget->remaining;
}
}
ExecutionResult executeTrusted(const char* source, Config config) {
    if (!source || config.memoryBytes < 2 * 1024 * 1024 || config.memoryBytes > 64 * 1024 * 1024 || config.interrupts < 10 || config.interrupts > 10000) {
        ExecutionResult invalid;
        invalid.category = "invalid_config";
        return invalid;
    }
    Budget budget;
    budget.remaining = config.interrupts;
    Memory memory;
    memory.limit = config.memoryBytes;
    std::unique_ptr<lua_State, decltype(&lua_close)> state(lua_newstate(allocate, &memory), lua_close);
    if (!state) return {};
    auto* L = state.get();
    luaL_openlibs(L);
    luaL_sandbox(L);
    luaL_sandboxthread(L);
    lua_setthreaddata(L, &budget);
    lua_callbacks(L)->interrupt = interrupt;
    const auto bytecode = Luau::compile(source);
    int status = luau_load(L, "=self-test", bytecode.data(), bytecode.size(), 0);
    const bool loadFailed = status != 0;
    if (!loadFailed) status = lua_pcall(L, 0, 1, 0);
    const std::string_view category = status == 0 ? "ok" :
        status == LUA_ERRMEM ? (memory.denied ? "memory_quota" : "memory_error") :
        loadFailed ? "load_error" : budget.exhausted ? "execution_budget" : "runtime_error";

    ExecutionResult result;
    result.category = category;
    result.status = status;
    if (status == 0 && lua_type(L, -1) == LUA_TNUMBER) result.number = lua_tonumber(L, -1);
    result.vmBytes = memory.used;
    result.peakBytes = memory.peak;
    result.remaining = budget.remaining;
    const bool accountingOk = memory.peak <= memory.limit && memory.used <= memory.peak;
    state.reset();
    result.accountingOk = accountingOk && memory.used == 0;
    return result;
}
}
