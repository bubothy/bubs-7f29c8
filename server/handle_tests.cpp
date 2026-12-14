#include "job_manager.h"
int main() {
    rcc::JobManager jobs(2);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto* w=jobs.world(*a);
    auto id=w->create(rcc::DataModel::Kind::folder,"Unique",w->root());
    if(!id) return 2;
    auto x=jobs.execute(*a,"saved=instanceChild(worldRoot(),'Unique'); return type(saved)=='userdata' and instanceAlive(saved) and 1 or 0");
    if(!x||x->status||x->number!=1) return 3;
    x=jobs.execute(*b,"return instanceChild(worldRoot(),'Unique')==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    if(!w->destroy(*id)||!w->create(rcc::DataModel::Kind::folder,"Unique",w->root())) return 5;
    x=jobs.execute(*a,"return not instanceAlive(saved) and instanceAlive(instanceChild(worldRoot(),'Unique')) and 1 or 0");
    if(!x||x->status||x->number!=1) return 6;
    x=jobs.execute(*a,"return instanceChild(saved,'anything')");
    if(!x||x->category!="runtime_error") return 7;
    x=jobs.execute(*b,"return instanceAlive({})");
    if(!x||x->category!="runtime_error") return 8;
    return jobs.shutdown()?0:9;
    return 0;
}
