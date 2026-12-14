#include "job_manager.h"
int main() {
    rcc::JobManager jobs(2);
    auto a=jobs.create(), b=jobs.create();
    if (!a || !b || jobs.emit(*a,1) || !jobs.start(*a) || !jobs.start(*b)) return 1;
    auto ok=[](const auto& r){return r && r->status==0 && r->accountingOk;};
    if (!ok(jobs.execute(*a,"total=0; EngineEvent:Connect(function(v) total+=v end)"))) return 2;
    if (!ok(jobs.execute(*b,"total=0; EngineEvent:Connect(function(v) total+=v end)"))) return 3;
    if (!ok(jobs.emit(*a,42))) return 4;
    auto x=jobs.execute(*a,"return total"), y=jobs.execute(*b,"return total");
    if (!ok(x)||!ok(y)||x->number!=42||y->number!=0) return 5;
    if (!ok(jobs.execute(*a,"EngineEvent:Connect(function() error('callback') end)"))) return 6;
    auto bad=jobs.emit(*a,1);
    if (!bad||bad->status==0||jobs.state(*a)!=rcc::JobState::failed||jobs.world(*a)||jobs.emit(*a,1)) return 7;
    if (!ok(jobs.emit(*b,7))) return 8;
    auto stats=jobs.stats();
    if(stats.executions!=8 || stats.errors!=1) return 9;
    return jobs.shutdown() && !jobs.emit(*b,1) ? 0 : 10;
    return 0;
}
