#include "engine_clock.h"
int main() {
    rcc::JobManager jobs(2);
    rcc::EngineClock clock(jobs);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)||!clock.attach(*a)||!clock.attach(*b)) return 1;
    auto x=jobs.execute(*a,R"(local rs=game:GetService("RunService")
assert(rs.Heartbeat==EngineEvent and rs.Heartbeat==rs.Heartbeat)
assert(rs.Heartbeat.Fire==nil and rs.Heartbeat.Destroy==nil)
assert(not pcall(function() rs.Heartbeat=Signal.new() end))
assert(not pcall(function() return workspace.Heartbeat end))
local fake=Instance.new("Folder"); fake.Name="RunService"
assert(not pcall(function() return fake.Heartbeat end))
n=0; total=0
connection=rs.Heartbeat:Connect(function(dt) n+=1; total+=dt end)
EngineEvent=nil
assert(rs.Heartbeat~=nil))");
    auto y=jobs.execute(*b,"n=0; game:GetService('RunService').Heartbeat:Connect(function() n+=10 end)");
    if(!x||!y||x->status||y->status) return 2;
    auto report=clock.advance(rcc::EngineClock::step);
    if(!report||report->delivered!=2) return 3;
    x=jobs.execute(*a,"assert(n==1 and math.abs(total-1/60)<1e-9); connection:Disconnect()");
    y=jobs.execute(*b,"return n");
    if(!x||x->status||!y||y->number!=10) return 4;
    report=clock.advance(rcc::EngineClock::step);
    x=jobs.execute(*a,"return n");
    y=jobs.execute(*b,"return n");
    if(!report||report->delivered!=2||!x||x->number!=1||!y||y->number!=20) return 5;
    return jobs.shutdown()?0:6;
    return 0;
}
