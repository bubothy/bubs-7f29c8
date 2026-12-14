#include "job_manager.h"
int main(){
    rcc::JobManager jobs(2);
    auto a=jobs.create(),b=jobs.create();
    if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
    auto x=jobs.execute(*a,"m=Instance.new('Model',workspace); p=Instance.new('Part',m); p.Name='Gate'; return workspace:FindFirstChild('Model')==m and m:FindFirstChild('Gate')==p and #workspace:GetChildren()==1 and #workspace:GetDescendants()==2 and p:IsA('Part') and p:IsA('BasePart') and p:IsA('Instance') and not p:IsA('Folder') and p:IsDescendantOf(workspace) and not workspace:IsDescendantOf(p) and 1 or 0");
    if(!x||x->status||x->number!=1) return 2;
    x=jobs.execute(*a,"local s=game:GetService('ServerStorage'); return s==game:GetService('ServerStorage') and s:IsA('ServerStorage') and game:GetService('Workspace')==workspace and workspace:FindFirstChild('missing')==nil and 1 or 0");
    if(!x||x->status||x->number!=1) return 3;
    x=jobs.execute(*a,"local destroy=p.Destroy; local ok=pcall(function() workspace:Destroy() end); m:Destroy(); local stale=pcall(function() destroy(p) end); return not ok and not stale and #workspace:GetChildren()==0 and not instanceAlive(p) and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    x=jobs.execute(*b,"return #workspace:GetChildren()==0 and 1 or 0");
    if(!x||x->status||x->number!=1) return 5;
    return jobs.shutdown()?0:6;
    return 0;
}
