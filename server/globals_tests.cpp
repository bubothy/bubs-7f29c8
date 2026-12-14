#include "job_manager.h"
int main() {
    rcc::JobManager jobs(2);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto* w=jobs.world(*a);
    auto ws=w->getService("Workspace");
    if(!ws||w->size()!=2||!w->create(rcc::DataModel::Kind::folder,"Unique",*ws)) return 2;
    auto x=jobs.execute(*a,"return game==worldRoot() and workspace==instanceChild(game,'Workspace') and game~=workspace and instanceAlive(workspace) and 1 or 0");
    if(!x||x->status||x->number!=1) return 3;
    x=jobs.execute(*a,"return instanceChild(workspace,'Unique')~=nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    x=jobs.execute(*b,"return instanceChild(workspace,'Unique')==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 5;
    auto standalone=rcc::executeTrusted("return game==nil and workspace==nil and 1 or 0");
    if(standalone.status||standalone.number!=1) return 6;
    rcc::JobManager tiny(1,1);
    auto t=tiny.create();
    if(!t||!tiny.start(*t)) return 7;
    x=tiny.execute(*t,"return instanceAlive(game) and workspace==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 8;
    return jobs.shutdown()&&tiny.shutdown()?0:9;
    return 0;
}
