#include "job_manager.h"
#include "engine_clock.h"
#include <iostream>
int main() {
    for(int cycle=0;cycle<32;++cycle) {
        rcc::JobManager jobs(2);
        auto a=jobs.create(),b=jobs.create();
        if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
        auto* w=jobs.world(*a);
        auto setup=jobs.execute(*a,"local p=game:GetService('Players'); assert(p.PlayerAdded.Fire==nil); p.PlayerAdded:Connect(function(u) assert(u.Parent==p); added=u.UserId end); p.PlayerRemoving:Connect(function(u) assert(u.Parent==p); removed=u.UserId end)");
        if(!setup || setup->status || !jobs.addPlayer(*a,42,"Tester")) return 10;
        auto p=w->playerByUserId(42);
        auto event=jobs.execute(*a,"return added");
        if(!event || event->status || event->number!=42) return 11;
        if(!p||w->addPlayer(42,"Duplicate")||w->addPlayer(0,"Invalid")||w->destroy(*p)||w->setParent(*p,w->root())) return 2;
        auto x=jobs.execute(*a,"local p=game:GetService('Players'); local u=p:GetPlayerByUserId(42); assert(u:IsA('Player') and u.ClassName=='Player' and u.Parent==p and #p:GetPlayers()==1); saved=u; task.spawn(function() seen=u.UserId end); return u.UserId");
        if(!x||x->status||x->number!=42) { std::cerr<<"player binding failed\n"; return 3; }
        x=jobs.execute(*b,"return #game:GetService('Players'):GetPlayers()");
        if(!x||x->status||x->number!=0) return 4;
        rcc::EngineClock clock(jobs);
        if(!clock.attach(*a)||!clock.advance(rcc::EngineClock::step)) return 5;
        x=jobs.execute(*a,"return seen");
        if(!x||x->status||x->number!=42) return 6;
        if(!jobs.removePlayer(*a,42)||w->removePlayer(42)||w->get(*p)) return 7;
        x=jobs.execute(*a,"return (removed==42 and not instanceAlive(saved) and #game:GetService('Players'):GetPlayers()==0) and 1 or 0");
        if(!x||x->status||x->number!=1) return 8;
        if(!jobs.shutdown()) return 9;
    }
    return 0;
    return 0;
}
