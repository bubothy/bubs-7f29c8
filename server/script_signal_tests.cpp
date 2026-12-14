#include "runtime.h"
int main(){
    rcc::RuntimeSession a,b;
    auto x=a.execute(R"(
        s=Signal.new()
        total=0
        c=s:Connect(function(n) total+=n end)
        s:Fire(20)
        s:Fire(22)
        return total
    )");
    if(x.status||x.number!=42) return 1;
    auto y=a.execute("c:Disconnect(); s:Fire(100); return c:IsConnected() and 0 or total");
    if(y.status||y.number!=42) return 2;
    auto z=b.execute("return s == nil and 1 or 0");
    if(z.status||z.number!=1) return 3;
    auto q=a.execute(R"(
        local t=Signal.new()
        local bad=t:Connect(function() error("test") end)
        local ok=pcall(function() t:Fire(1) end)
        bad:Disconnect()
        t:Fire(1)
        t:Destroy()
        return (not ok and not pcall(function() t:Fire(1) end)) and 1 or 0
    )");
    if(q.status||q.number!=1) return 4;
    return a.close()&&b.close()?0:5;
    return 0;
}
