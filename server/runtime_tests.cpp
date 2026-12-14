#include "runtime.h"
int main() {
    using namespace rcc;
    auto a = executeTrusted("x = 42; return x");
    auto b = executeTrusted("assert(x == nil); return 7");
    if (!a.accountingOk || a.category != "ok" || a.number != 42 || !b.accountingOk || b.number != 7) return 1;
    auto c = executeTrusted("return 'text'");
    if (!c.accountingOk || c.category != "ok" || c.number) return 2;
    auto d = executeTrusted("while true do end", Config{2 * 1024 * 1024, 10});
    if (!d.accountingOk || d.category != "execution_budget" || d.remaining != 0) return 3;
    auto e = executeTrusted("return 1", Config{0, 10});
    if (e.category != "invalid_config") return 4;
    return 0;
    return 0;
}
