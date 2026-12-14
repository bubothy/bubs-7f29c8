#include "runtime.h"
int main() {
    rcc::RuntimeSession a,b;
    for(unsigned i=1;i<=32;++i) {
        auto x=a.resumeCoroutineById(i,"local n=40; coroutine.yield(n); return n+2");
        if(x.category!="yielded"||x.number!=40) return 1;
    }
    if(a.resumeCoroutineById(33,"return 1").category!="coroutine_capacity") return 2;
    if(a.resumeCoroutineById(1,"return 1").category!="invalid_coroutine_state") return 3;
    if(b.resumeCoroutineById(1,"return 7").number!=7) return 4;
    for(unsigned i=32;i>0;--i) {
        auto x=a.resumeCoroutineById(i);
        if(x.status||x.number!=42||!x.accountingOk) return 5;
    }
    if(a.resumeCoroutineById(1).category!="invalid_coroutine_state") return 6;
    if(a.resumeCoroutineById(33,"coroutine.yield()").category!="yielded") return 7;
    if(a.resumeCoroutine("coroutine.yield()").category!="yielded") return 8;
    if(!a.close()||!b.close()) return 9;
    return 0;
    return 0;
}
