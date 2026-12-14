#include <iostream>
#include "job_manager.h"
#include <string_view>
#include <memory>
#include <cstdlib>
#include <cstddef>
#include <algorithm>
#include <chrono>
#include <charconv>
#include <cstdint>
#include <Luau/Compiler.h>
#include <lua.h>
#include <lualib.h>

namespace {
struct Config {
    std::size_t memoryBytes = 4 * 1024 * 1024;
    unsigned interrupts = 100;
};
bool parseNumber(std::string_view value, unsigned& out, unsigned low, unsigned high) {
    if (value.empty()) return false;
    unsigned n = 0;
    auto result = std::from_chars(value.data(), value.data() + value.size(), n);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || n < low || n > high) return false;
    out = n;
    return true;
}
bool parseConfig(int argc, char** argv, Config& config) {
    bool memorySeen = false, interruptsSeen = false;
    for (int i = 2; i < argc; i += 2) {
        if (i + 1 >= argc) return false;
        std::string_view key = argv[i];
        unsigned n = 0;
        if (key == "--memory-mib" && !memorySeen && parseNumber(argv[i+1], n, 2, 64)) {
            config.memoryBytes = std::size_t(n) * 1024 * 1024;
            memorySeen = true;
        } else if (key == "--interrupt-budget" && !interruptsSeen && parseNumber(argv[i+1], n, 10, 10000)) {
            config.interrupts = n;
            interruptsSeen = true;
        } else return false;
    }
    return true;
}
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
bool check(const char* source, std::string_view expectedCategory, double expected = 0, Config config = {}) {
    Budget budget;
    budget.remaining = config.interrupts;
    Memory memory;
    memory.limit = config.memoryBytes;
    std::unique_ptr<lua_State, decltype(&lua_close)> state(lua_newstate(allocate, &memory), lua_close);
    if (!state) { std::cerr << "level=error category=vm_init\n"; return false; }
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
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const bool passed = category == expectedCategory &&
        (status != 0 || (lua_type(L, -1) == LUA_TNUMBER && lua_tonumber(L, -1) == expected));
    std::cout << "timestamp_ms=" << now << " level=" << (passed ? "info" : "error")
              << " category=" << category << " status=" << status
              << " vm_bytes=" << memory.used << " peak_bytes=" << memory.peak
              << " interrupt_remaining=" << budget.remaining
              << " test_passed=" << (passed ? "true" : "false") << '\n';
    const bool accountingOk = memory.peak <= memory.limit && memory.used <= memory.peak;
    state.reset();
    if (memory.used != 0) std::cerr << "level=error category=allocation_cleanup\n";
    return passed && accountingOk && memory.used == 0;
}
}
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "RCCService 0.1.0-alpha\n";
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--check-config") {
        Config config;
        if (!parseConfig(argc, argv, config)) {
            std::cerr << "Invalid runtime configuration\n";
            return 2;
        }
        std::cout << "memory_bytes=" << config.memoryBytes << " interrupt_budget=" << config.interrupts << '\n';
        return check("return 42", "ok", 42, config) ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--job-demo") {
        rcc::JobManager jobs(1);
        auto id = jobs.create();
        if (!id || !jobs.start(*id)) return 1;
        const bool ok = check("return 42", "ok", 42);
        if (!jobs.finish(*id, ok) || !jobs.remove(*id)) return 1;
        return ok ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--self-test") {
        bool ok = true;
        ok &= check("return 6 * 7", "ok", 42);
        ok &= check("local =", "load_error");
        ok &= check("error('test')", "runtime_error");
        ok &= check("assert(io == nil and package == nil and loadfile == nil); return 1", "ok", 1);
        ok &= check("while true do end", "execution_budget");
        ok &= check("return string.rep(\'x\', 8 * 1024 * 1024)", "memory_quota");
        std::cout << (ok ? "Luau smoke tests passed\n" : "Luau smoke tests failed\n");
        return ok ? 0 : 1;
    }
    std::cerr << "Usage: rccservice --version | --job-demo | --self-test | --check-config [--memory-mib N] [--interrupt-budget N]\n";
    return 2;
}
