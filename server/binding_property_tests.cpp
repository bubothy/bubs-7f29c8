#include "job_manager.h"
int main(){
    rcc::JobManager jobs(2);
    auto a=jobs.create(),b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto x=jobs.execute(*a,"p=Instance.new('Part',workspace); p.Name='Platform'; p.Anchored=true; p.CanCollide=false; p.Transparency=0.5; p.Reflectance=0.25; return p.Name=='Platform' and p.Anchored and not p.CanCollide and p.Transparency==0.5 and p.Reflectance==0.25 and 1 or 0");
    if(!x||x->status||x->number!=1) return 2;
    auto w=jobs.world(*a); auto ws=w->getService("Workspace"); auto p=w->findFirstChild(*ws,"Platform");
    if(!p||w->getProperty(*p,"Anchored")!=rcc::DataModel::Property{true}) return 3;
    x=jobs.execute(*a,"local a=pcall(function() p.Transparency=2 end); local b=pcall(function() p.Anchored=1 end); local c=pcall(function() workspace.Name='Bad' end); local d=pcall(function() return p.NonexistentProperty end); return not a and not b and not c and not d and p.Transparency==0.5 and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    x=jobs.execute(*b,"return instanceChild(workspace,'Platform')==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 5;
    if(!w->destroy(*p)) return 6;
    x=jobs.execute(*a,"local ok=pcall(function() return p.Name end); return not ok and 1 or 0");
    if(!x||x->status||x->number!=1) return 7;
    return jobs.shutdown()?0:8;
    return 0;
}
