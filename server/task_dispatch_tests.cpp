#include "runtime.h"
#include <iostream>
int main() {
    rcc::RuntimeSession a,b;
    auto check=[](bool ok,int n){if(!ok) std::cerr<<"task check "<<n<<" failed\n";return ok;};
    auto x=a.execute("total=0; task.spawn(function(n) total+=n; task.wait(); total+=10 end,2); task.defer(function() total+=3 end); task.delay(0.05,function() total+=20 end); local id=task.delay(0,function() total+=100 end); assert(task.cancel(id)); return total");
    if(!check(x.status==0&&x.number==0,1)) return 1;
    if(!check(a.emit(1.0/60).status==0,2)) return 2;
    if(!check(a.execute("return total").number==5,3)) return 3;
    if(!check(a.emit(1.0/60).status==0,4)) return 4;
    if(!check(a.execute("return total").number==15,5)) return 5;
    if(!check(a.emit(1.0/60).status==0,6)) return 6;
    if(!check(a.execute("return total").number==35,7)) return 7;
    if(!check(b.emit(1.0/60).status==0&&b.execute("return total").number==std::nullopt,8)) return 8;
    if(!check(a.execute("task.spawn(function() error('expected') end)").status==0,9)) return 9;
    if(!check(a.emit(1.0/60).status!=0,10)) return 10;
    return a.close()&&b.close()?0:11;
    return 0;
}
