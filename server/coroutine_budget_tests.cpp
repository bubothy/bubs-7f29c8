#include "runtime.h"
int main(){
    rcc::RuntimeSession good;
    auto a=good.execute("local c=coroutine.create(function() coroutine.yield(20); return 22 end); local ok,x=coroutine.resume(c); assert(ok); local ok2,y=coroutine.resume(c); assert(ok2); return x+y");
    if(a.status!=0||a.number!=42||!good.close()) return 1;
    rcc::RuntimeSession bad;
    auto b=bad.execute("local c=coroutine.create(function() while true do end end); coroutine.resume(c); return 42");
    if(b.status==0||b.category!="execution_budget"||bad.execute("return 1").status==0||!bad.close()) return 2;
    rcc::RuntimeSession event;
    if(event.execute("EngineEvent:Connect(function() local c=coroutine.create(function() while true do end end); coroutine.resume(c) end)").status!=0) return 3;
    auto e=event.emit(1);
    if(e.status==0||e.category!="execution_budget"||!event.close()) return 4;
    return 0;
    return 0;
}
