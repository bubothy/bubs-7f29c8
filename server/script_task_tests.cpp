#include "runtime.h"
#include "script_tasks.h"
#include <string>
#include <iostream>
int fail(int n) { std::cerr << "registry assertion failed: " << n << '\n'; return n; }
int main() {
    rcc::RuntimeSession a,b;
    std::string setup="registry=(function()\n";
    setup+=rcc::scriptTaskSource;
    setup+="\nend)()";
    if(a.execute(setup.c_str()).status||b.execute(setup.c_str()).status) return fail(1);
    auto x=a.execute("local id=registry.register(function() return 42 end); local callback=registry.take(id); return callback()");
    if(x.status||x.number!=42) return fail(2);
    // Fill in bounded batches so the capacity test does not also stress the interrupt budget.
    for(int batch=0;batch<8;++batch) {
        x=a.execute("for i=1,16 do registry.register(function() end) end; return registry.pending()");
        if(x.status||x.number!=(batch+1)*16) {
            std::cerr << "fill batch=" << batch << " category=" << x.category << " status=" << x.status << '\n';
            return fail(3);
        }
    }
    x=a.execute("local ok=pcall(registry.register,function() end); return (not ok and registry.pending()==128) and 1 or 0");
    std::cerr << "capacity probe category=" << x.category << " status=" << x.status << " number=" << x.number.value_or(-1) << '\n';
    if(x.status||x.number!=1) return fail(3);
    x=b.execute("return registry.pending()");
    if(x.status||x.number!=0) return fail(4);
    x=a.execute("local ok=registry.cancel(2); return (ok and not registry.cancel(2) and registry.pending()==127) and 1 or 0");
    if(x.status||x.number!=1) return fail(5);
    x=a.execute("local id=registry.register(function() end); return id");
    if(x.status||x.number!=130) return fail(6);
    return a.close()&&b.close()?0:7;
    return 0;
}
