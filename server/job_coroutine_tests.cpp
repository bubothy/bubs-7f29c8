#include "job_manager.h"
int main() {
    rcc::JobManager jobs(3);
    auto a=jobs.create(), b=jobs.create(), c=jobs.create();
    if(!a||!b||!c||!jobs.start(*a)||!jobs.start(*b)) return 1;
    if(jobs.resumeCoroutine(*c,1,"return 1")||jobs.resumeCoroutine(*a,0,"return 1")) return 2;
    auto x=jobs.resumeCoroutine(*a,1,"local n=40; coroutine.yield(n); return n+2");
    if(!x||x->category!="yielded"||x->number!=40||!x->accountingOk) return 3;
    x=jobs.resumeCoroutine(*a,1,"return 0");
    if(!x||x->category!="invalid_coroutine_state"||jobs.state(*a)!=rcc::JobState::running) return 4;
    x=jobs.resumeCoroutine(*b,1,"return 7");
    if(!x||x->status||x->number!=7) return 5;
    x=jobs.resumeCoroutine(*a,1);
    if(!x||x->status||x->number!=42) return 6;
    x=jobs.resumeCoroutine(*a,2,"coroutine.yield(); error('failure')");
    if(!x||x->category!="yielded") return 7;
    x=jobs.resumeCoroutine(*a,2);
    if(!x||x->category!="runtime_error"||jobs.state(*a)!=rcc::JobState::failed||jobs.world(*a)) return 8;
    if(jobs.resumeCoroutine(*a,2)||jobs.stats().executions!=5||jobs.stats().errors!=1) return 9;
    x=jobs.resumeCoroutine(*b,2,"coroutine.yield()");
    if(!x||x->category!="yielded"||!jobs.shutdown()||jobs.resumeCoroutine(*b,2)) return 10;
    return 0;
    return 0;
}
