#include "job_manager.h"
#include <limits>
int main(){
    using D=rcc::DataModel;
    rcc::JobManager jobs(2,12);
    for(int cycle=0;cycle<32;++cycle){
        auto a=jobs.create(),b=jobs.create();
        if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
        auto x=jobs.world(*a),y=jobs.world(*b);
        if(!x||!y) return 2;
        auto w=x->getService("Workspace"),s=x->getService("ServerStorage"),v=y->getService("Workspace");
        if(!w||!s||!v||x->getService("Workspace")!=w) return 3;
        auto m=x->create(D::Kind::model,"Building",*w);
        if(!m) return 4;
        auto p=x->create(D::Kind::part,"Wall",*m);
        if(!p||!x->setProperty(*p,"Position",D::Vector3{1,2,3})||
           !x->setProperty(*p,"Name",std::string("Gate"))||
           x->setProperty(*p,"Transparency",std::numeric_limits<double>::quiet_NaN())) return 5;
        if(x->findFirstChild(*m,"Gate")!=p||x->findFirstChild(*m,"Wall")||
           x->getProperty(*p,"Position")!=D::Property{D::Vector3{1,2,3}}) return 6;
        if(x->setParent(*m,*p)||x->destroy(*w)||x->setParent(*s,*m)||
           x->setProperty(*s,"Name",std::string("Bad"))) return 7;
        if(!x->setParent(*p,*s)||!x->destroy(*m)||!x->get(*p)||
           x->findFirstChild(*s,"Gate")!=p||!y->children(*v).empty()) return 8;
        if(!x->destroy(*p)||x->getProperty(*p,"Position")||x->size()!=3) return 9;
        auto ok=jobs.execute(*a,"return 42");
        if(!ok||ok->status!=0||ok->number!=42||jobs.world(*a)!=x) return 10;
        auto err=jobs.execute(*b,"error('integration')");
        if(!err||err->status==0||jobs.world(*b)||jobs.state(*b)!=rcc::JobState::failed) return 11;
        if(!jobs.finish(*a,true)||jobs.world(*a)||!jobs.remove(*a)||!jobs.remove(*b)||jobs.size()!=0) return 12;
    }
    auto stats=jobs.stats();
    if(stats.executions!=64||stats.errors!=32||!jobs.shutdown()||!jobs.shutdown()||jobs.create()) return 13;
    return 0;
    return 0;
}
