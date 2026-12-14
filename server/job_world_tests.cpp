#include "job_manager.h"
int main(){
    using D=rcc::DataModel;
    rcc::JobManager jobs(3,4);
    auto a=jobs.create(),b=jobs.create(),c=jobs.create();
    if(!a||!b||!c||jobs.world(*a)||jobs.world(999)) return 1;
    if(!jobs.start(*a)||!jobs.start(*b)) return 2;
    auto x=jobs.world(*a),y=jobs.world(*b);
    if(!x||!y||x==y) return 3;
    auto wx=x->getService("Workspace"),wy=y->getService("Workspace");
    if(!wx||!wy) return 4;
    auto p=x->create(D::Kind::part,"Part",*wx);
    if(!p||!x->setProperty(*p,"Anchored",true)||y->get(*p)||!y->children(*wy).empty()) return 5;
    auto q=y->create(D::Kind::part,"Other",*wy);
    if(!q||y->getProperty(*q,"Anchored")!=D::Property{false}) return 6;
    if(!x->create(D::Kind::folder,"Full",*wx)||x->create(D::Kind::part,"Overflow",*wx)||!y->create(D::Kind::folder,"Space",*wy)) return 7;
    if(!jobs.finish(*a,true)||jobs.world(*a)||!jobs.remove(*a)) return 8;
    auto error=jobs.execute(*b,"error('test')");
    if(!error||error->status==0||jobs.world(*b)) return 9;
    if(!jobs.start(*c)||!jobs.world(*c)||jobs.world(*c)->size()!=2) return 10;
    if(!jobs.shutdown()||jobs.world(*c)||!jobs.shutdown()) return 11;
    return 0;
    return 0;
}
