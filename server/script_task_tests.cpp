#include "runtime.h"
#include "script_tasks.h"
#include <string>
int main() {
    rcc::RuntimeSession a,b;
    std::string setup="registry=(function()\n";
    setup+=rcc::scriptTaskSource;
    setup+="\nend)()";
    if(a.execute(setup.c_str()).status||b.execute(setup.c_str()).status) return 1;
    auto x=a.execute("local id=registry.register(function() return 42 end); return registry.take(id)()");
    if(x.status||x.number!=42) return 2;
    x=a.execute("for i=1,128 do registry.register(function() end) end; local ok=pcall(registry.register,function() end); return (not ok and registry.pending()==128) and 1 or 0");
    if(x.status||x.number!=1) return 3;
    x=b.execute("return registry.pending()");
    if(x.status||x.number!=0) return 4;
    x=a.execute("local ok=registry.cancel(2); return (ok and not registry.cancel(2) and registry.pending()==127) and 1 or 0");
    if(x.status||x.number!=1) return 5;
    x=a.execute("local id=registry.register(function() end); return id");
    if(x.status||x.number!=130) return 6;
    return a.close()&&b.close()?0:7;
}
