#include "job_manager.h"
int main() {
    for (int cycle=0; cycle<32; ++cycle) {
        rcc::JobManager jobs(2, 8);
        auto a=jobs.create(), b=jobs.create();
        if(!a||!b||!jobs.start(*a)||!jobs.start(*b)) return 1;
        auto ok=[&](auto id,const char* source) {
            auto x=jobs.execute(id,source);
            return x && x->status==0 && x->accountingOk && x->number==1;
        };
        if(!ok(*a,R"lua(
            m=Instance.new('Model',workspace)
            p=Instance.new('Part',m)
            p.Name='Platform'
            p.Position=Vector3.new(3,4,0)
            p.Color=Color3.fromRGB(255,0,0)
            p.Anchored=true
            return m:FindFirstChild('Platform')==p and p.Position.Magnitude==5 and p.Color.R==1 and p.Anchored and 1 or 0
        )lua")) return 2;
        if(!ok(*b,"return #workspace:GetChildren()==0 and p==nil and 1 or 0")) return 3;
        if(!ok(*a,R"lua(
            local function bad(f) return not pcall(f) end
            return bad(function() workspace:Destroy() end)
                and bad(function() p.Position=workspace end)
                and bad(function() p.Size=Vector3.new(0,1,1) end)
                and bad(function() Instance.new('Workspace') end)
                and p.Position.X==3 and 1 or 0
        )lua")) return 4;
        if(!ok(*a,"m:Destroy(); return not instanceAlive(p) and #workspace:GetChildren()==0 and 1 or 0")) return 5;
        auto failed=jobs.execute(*a,"return p.Name");
        if(!failed||failed->status==0||!failed->accountingOk||jobs.world(*a)||jobs.state(*a)!=rcc::JobState::failed) return 6;
        if(!ok(*b,"return game:GetService('Workspace')==workspace and 1 or 0")) return 7;
        if(!jobs.shutdown()||!jobs.shutdown()||jobs.world(*b)) return 8;
    }
    return 0;
    return 0;
}
