#include "coroutine_lifecycle.h"
int main(){
    using C=rcc::CoroutineLifecycle;
    C c(2),other(1);
    auto a=c.create(),b=c.create();
    if(!a||!b||a==b||c.create()||c.state(*a)!=C::State::ready) return 1;
    if(c.suspend(*a)||c.finish(*a)||!c.resume(*a)||c.resume(*a)||c.resume(*b)) return 2;
    if(c.cancel(*a)||c.close()||!c.suspend(*a)||c.state(*a)!=C::State::suspended) return 3;
    if(!c.resume(*b)||!c.finish(*b)||c.state(*b)||!c.resume(*a)||!c.finish(*a)) return 4;
    auto d=c.create();
    if(!d||*d<=*b||!c.cancel(*d)||c.cancel(*d)||c.size()) return 5;
    auto e=c.create();
    if(!e||!c.close()||!c.close()||c.create()||c.resume(*e)||c.size()) return 6;
    auto x=other.create();
    if(!x||!other.resume(*x)||!other.suspend(*x)||!other.cancel(*x)) return 7;
    return 0;
    return 0;
}
