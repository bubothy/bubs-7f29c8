#include "runtime.h"
int main() {
    rcc::RuntimeSession a,b;
    if(a.resumeCoroutine().category!="invalid_coroutine_state") return 1;
    auto x=a.resumeCoroutine("local n=40; coroutine.yield(n); return n+2");
    if(x.category!="yielded"||x.number!=40||!x.accountingOk) return 2;
    if(a.resumeCoroutine("return 0").category!="invalid_coroutine_state") return 3;
    if(b.resumeCoroutine("return 7").number!=7) return 4;
    x=a.resumeCoroutine();
    if(x.status||x.number!=42||!x.accountingOk) return 5;
    if(a.resumeCoroutine().category!="invalid_coroutine_state") return 6;
    if(a.resumeCoroutine("coroutine.yield()").category!="yielded") return 7;
    if(!a.close()||!b.close()) return 8;
    rcc::RuntimeSession c;
    x=c.resumeCoroutine("coroutine.yield(); error('failure')");
    if(x.category!="yielded"||c.resumeCoroutine().category!="runtime_error") return 9;
    if(c.execute("return 1").category!="session_unavailable"||!c.close()) return 10;
    return 0;
    return 0;
}
