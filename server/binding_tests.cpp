#include "job_manager.h"
int main() {
    rcc::JobManager jobs(2);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto* w=jobs.world(*a);
    auto n=w->size();
    auto p=w->create(rcc::DataModel::Kind::folder,"Test",w->root());
    if(!p) return 2;
    auto x=jobs.execute(*a,"return worldSize()");
    auto y=jobs.execute(*b,"return worldSize()");
    if(!x||!y||x->status||y->status||x->number!=n+1||y->number!=n) return 3;
    if(!w->destroy(*p)) return 4;
    x=jobs.execute(*a,"return worldSize()");
    if(!x||x->status||x->number!=n) return 5;
    auto standalone=rcc::executeTrusted("return worldSize == nil and 1 or 0");
    if(standalone.status||standalone.number!=1) return 6;
    return jobs.shutdown()?0:7;
    return 0;
}
