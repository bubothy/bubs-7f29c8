#include "runtime.h"
#include <limits>
int main(){
    rcc::RuntimeSession a,b;
    if(a.execute("total=0; c=EngineEvent:Connect(function(n) total+=n end)").status) return 1;
    if(a.emit(20).status || a.emit(22).status) return 2;
    if(a.execute("return total").number!=42) return 3;
    if(b.emit(100).status || b.execute("return total==nil and 1 or 0").number!=1) return 4;
    if(a.execute("c:Disconnect(); return EngineEvent.Fire==nil and 1 or 0").number!=1) return 5;
    if(a.emit(100).status || a.execute("return total").number!=42) return 6;
    if(a.emit(std::numeric_limits<double>::infinity()).category!="invalid_event") return 7;
    if(a.execute("EngineEvent:Connect(function() error('callback') end)").status) return 8;
    if(a.emit(1).status==0 || a.execute("return 1").category!="session_unavailable") return 9;
    return a.close()&&b.close()?0:10;
    return 0;
}
