#include "engine_clock.h"
#include <limits>
int main(){
    rcc::JobManager jobs(2);
    rcc::EngineClock clock(jobs);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||clock.attach(*a)||!jobs.start(*a)||!jobs.start(*b)) return 1;
    if(!clock.attach(*a)||clock.attach(*a)||!clock.attach(*b)) return 2;
    auto x=jobs.execute(*a,"n=0; EngineEvent:Connect(function(dt) n+=1 end)");
    auto y=jobs.execute(*b,"EngineEvent:Connect(function(dt) error('tick') end)");
    if(!x||!y||x->status||y->status) return 3;
    if(clock.advance(-1)||clock.advance(std::numeric_limits<double>::infinity())) return 4;
    auto half=clock.advance(rcc::EngineClock::step/2);
    auto full=clock.advance(rcc::EngineClock::step/2);
    if(!half||half->steps||!full||full->steps!=1||full->delivered!=1||full->failed!=1) return 5;
    auto capped=clock.advance(1);
    if(!capped||capped->steps!=8||capped->delivered!=8||capped->droppedSeconds<=0) return 6;
    auto n=jobs.execute(*a,"return n");
    if(!n||n->number!=9||!clock.detach(*a)||clock.detach(*a)) return 7;
    auto empty=clock.advance(rcc::EngineClock::step);
    if(!empty||empty->delivered||!jobs.shutdown()||clock.advance(0)) return 8;
    return 0;
    return 0;
}
