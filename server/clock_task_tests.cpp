#include "engine_clock.h"
int main(){
    rcc::JobManager jobs(1);
    rcc::EngineClock clock(jobs);
    auto a=clock.schedule(2),b=clock.schedule(0),c=clock.schedule(3);
    if(!a||!b||!c||!clock.cancel(*c)) return 1;
    auto r=clock.advance(rcc::EngineClock::step/2);
    if(!r||r->steps||!r->ready.empty()) return 2;
    r=clock.advance(rcc::EngineClock::step/2);
    if(!r||r->ready!=std::vector<rcc::TaskQueue::Id>{*b}) return 3;
    r=clock.advance(rcc::EngineClock::step);
    if(!r||r->ready!=std::vector<rcc::TaskQueue::Id>{*a}) return 4;
    auto d=clock.schedule(9);
    if(!d) return 5;
    r=clock.advance(1);
    if(!r||r->steps!=8||!r->ready.empty()||r->droppedSeconds<=0) return 6;
    r=clock.advance(rcc::EngineClock::step);
    if(!r||r->ready!=std::vector<rcc::TaskQueue::Id>{*d}) return 7;
    jobs.shutdown();
    return clock.schedule(1)||clock.advance(1)?8:0;
    return 0;
}
