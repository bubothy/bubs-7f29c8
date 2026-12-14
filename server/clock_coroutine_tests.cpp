#include "engine_clock.h"
int main() {
    rcc::JobManager jobs(2);
    auto a=jobs.create(),b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    rcc::EngineClock clock(jobs);
    auto x=jobs.resumeCoroutine(*a,1,"coroutine.yield(); done=42");
    if(!x||x->category!="yielded") return 2;
    auto id=clock.scheduleResume(*a,1,2);
    if(!id||clock.scheduleResume(*a,1,1)||clock.scheduleResume(*a,0,1)) return 3;
    auto r=clock.advance(clock.step);
    if(!r||r->resumed) return 4;
    r=clock.advance(clock.step);
    if(!r||r->resumed!=1||r->resumeFailed||r->resumeRejected) return 5;
    x=jobs.execute(*a,"return done");
    if(!x||x->number!=42) return 6;
    if(clock.scheduleResume(*a,9,1)) return 7;
    if(jobs.resumeCoroutine(*a,9,"coroutine.yield()") ->category!="yielded") return 7;
    auto cancelled=clock.scheduleResume(*a,9,1);
    if(!cancelled||!clock.cancel(*cancelled)) return 7;
    if(!clock.scheduleResume(*a,9,1)) return 8;
    if(jobs.resumeCoroutine(*a,9)->status!=0) return 8;
    if(jobs.resumeCoroutine(*a,9,"coroutine.yield(); wrong=1")->category!="yielded") return 8;
    x=jobs.resumeCoroutine(*b,1,"coroutine.yield(); error('failure')");
    if(!x||x->category!="yielded"||!clock.scheduleResume(*b,1,1)) return 9;
    r=clock.advance(clock.step);
    if(!r||r->resumeRejected!=1||r->resumeFailed!=1||jobs.state(*b)!=rcc::JobState::failed||jobs.state(*a)!=rcc::JobState::running) return 10;
    if(jobs.execute(*a,"return wrong")->number) return 11;
    if(jobs.resumeCoroutine(*a,9)->status!=0) return 12;
    return jobs.shutdown()?0:13;
    return 0;
}
