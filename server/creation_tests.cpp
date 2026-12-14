#include "job_manager.h"
int main() {
    rcc::JobManager jobs(2, 5);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto x=jobs.execute(*a,"local f=Instance.new('Folder',workspace); local p=Instance.new('Part',f); local m=Instance.new('Model'); return instanceChild(f,'Part')==p and instanceChild(game,'Model')==m and instanceAlive(p) and 1 or 0");
    if(!x||x->status||x->number!=1||jobs.world(*a)->size()!=5) return 2;
    x=jobs.execute(*a,"local ok=pcall(Instance.new,'Part',workspace); return not ok and worldSize()==5 and 1 or 0");
    if(!x||x->status||x->number!=1) return 3;
    x=jobs.execute(*b,"local a=pcall(Instance.new,'Workspace'); local b=pcall(Instance.new,42); local c=pcall(Instance.new,'Part',42); return not a and not b and not c and worldSize()==2 and instanceChild(workspace,'Folder')==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    auto standalone=rcc::executeTrusted("return Instance==nil and 1 or 0");
    if(standalone.status||standalone.number!=1) return 5;
    return jobs.shutdown()?0:6;
    return 0;
}
