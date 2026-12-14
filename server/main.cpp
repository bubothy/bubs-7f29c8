#include <iostream>
#include <string_view>
#include <memory>
#include <Luau/Compiler.h>
#include <lua.h>
#include <lualib.h>

namespace {
struct Budget { unsigned remaining = 100; };
void interrupt(lua_State* L, int gc) {
    if (gc >= 0) return;
    auto* budget = static_cast<Budget*>(lua_getthreaddata(L));
    if (budget && budget->remaining-- == 0)
        luaL_error(L, "execution budget exceeded");
}
bool check(const char* source, bool expectSuccess, double expected = 0) {
    Budget budget;
    std::unique_ptr<lua_State, decltype(&lua_close)> state(luaL_newstate(), lua_close);
    if (!state) return false;
    auto* L = state.get();
    luaL_openlibs(L);
    luaL_sandbox(L);
    luaL_sandboxthread(L);
    lua_setthreaddata(L, &budget);
    lua_callbacks(L)->interrupt = interrupt;
    const auto bytecode = Luau::compile(source);
    int status = luau_load(L, "=self-test", bytecode.data(), bytecode.size(), 0);
    if (status == 0) status = lua_pcall(L, 0, 1, 0);
    if (!expectSuccess) return status != 0;
    return status == 0 && lua_type(L, -1) == LUA_TNUMBER && lua_tonumber(L, -1) == expected;
}
}
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "RCCService 0.0.2-alpha\n";
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--self-test") {
        bool ok = true;
        ok &= check("return 6 * 7", true, 42);
        ok &= check("local =", false);
        ok &= check("error('test')", false);
        ok &= check("assert(io == nil and package == nil and loadfile == nil); return 1", true, 1);
        ok &= check("while true do end", false);
        std::cout << (ok ? "Luau smoke tests passed\n" : "Luau smoke tests failed\n");
        return ok ? 0 : 1;
    }
    std::cerr << "Usage: rccservice --version | --self-test\n";
    return 2;
}
