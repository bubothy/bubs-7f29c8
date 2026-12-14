#include "job_manager.h"
int main(){
    rcc::JobManager jobs(2, 8);
    auto a=jobs.create(), b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto x=jobs.execute(*a,R"lua(
        local names={'RunService','ServerScriptService','StarterGui','StarterPlayer'}
        for _,name in ipairs(names) do
            local s=game:GetService(name)
            if s.Name~=name or s~=game:GetService(name) then return 0 end
            if pcall(function() s:Destroy() end) then return 0 end
        end
        return 1
    )lua");
    if(!x||x->status||x->number!=1) return 2;
    if(jobs.world(*a)->size()!=6||jobs.world(*b)->size()!=2) return 3;
    x=jobs.execute(*b,"return game:GetService('RunService').Name=='RunService' and 1 or 0");
    if(!x||x->status||x->number!=1||jobs.world(*b)->size()!=3) return 4;
    return jobs.shutdown()?0:5;
    return 0;
}
