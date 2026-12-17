#include "job_manager.h"
#include <iostream>
#include <algorithm>
#include <string>

int main() {
    rcc::JobManager jobs(2);
    auto job=jobs.create(),other=jobs.create();
    if(!job || !other || !jobs.start(*job) || !jobs.start(*other)) return 1;
    auto check=[&](auto id,const char* label,const char* script) {
        auto result=jobs.execute(id,script);
        if(result && !result->status && result->number==1 && result->accountingOk) return true;
        std::cerr<<label<<" failed";
        if(result) {
            std::cerr<<": category="<<result->category<<" status="<<result->status
                     <<" remaining="<<result->remaining<<" accounting="<<result->accountingOk
                     <<" vmBytes="<<result->vmBytes;
            if(result->number) std::cerr<<" result="<<*result->number;
        } else std::cerr<<": no execution result";
        std::cerr<<"\n";
        return false;
    };
    if(!check(*job,"setup",R"(
        V=Vector3.new
        origin=V()
        direction=V(20,0,0)
        ps=game:GetService("PhysicsService")
        ps:RegisterCollisionGroup("Ghost")
        assert(ps:IsCollisionGroupRegistered("Ghost"))
        assert(ps:GetRegisteredCollisionGroups()[2].name=="Ghost")
        folder=Instance.new("Folder",workspace)
        a=Instance.new("Part",folder)
        b=Instance.new("Part",workspace)
        a.Size=V(2,2,2)
        b.Size=a.Size
        a.Position=V(5,0,0)
        b.Position=V(10,0,0)
        a.CollisionGroup="Ghost"
        r=RaycastParams.new()
        o=OverlapParams.new()
        return 1
    )")) return 2;
    if(!check(*job,"casts",R"(
        local hit=workspace:Raycast(origin,direction)
        assert(hit.Instance==a and hit.Distance==4 and hit.Normal.X==-1 and hit.Position.X==4)
        assert(not workspace:Raycast(origin,V(3,0,0)))
        assert(not workspace:Raycast(origin,origin))
        assert(math.abs(workspace:Spherecast(origin,1,direction).Distance-3)<1e-6)
        assert(math.abs(workspace:Blockcast(CFrame.new(origin),a.Size,direction).Distance-3)<1e-6)
        assert(not workspace:Spherecast(V(0,1.9,1.9),1,direction))
        assert(workspace:Spherecast(a.Position,1,direction).Instance==b)
        assert(not pcall(function() hit.Distance=0 end))
        return 1
    )")) return 3;
    if(!check(*job,"filters",R"(
        r.FilterType=Enum.RaycastFilterType.Include
        assert(not workspace:Raycast(origin,direction,r))
        r.FilterDescendantsInstances={folder}
        r.FilterDescendantsInstances[1]=b
        assert(workspace:Raycast(origin,direction,r).Instance==a)
        r.FilterType=Enum.RaycastFilterType.Exclude
        assert(workspace:Raycast(origin,direction,r).Instance==b)
        ps:CollisionGroupSetCollidable("Ghost","Default",false)
        assert(not ps:CollisionGroupsAreCollidable("Default","Ghost"))
        assert(workspace:Raycast(origin,direction).Instance==b)
        o.CollisionGroup="Ghost"
        assert(workspace:GetPartBoundsInRadius(origin,20,o)[1]==a)
        ps:CollisionGroupSetCollidable("Default","Ghost",true)
        a.CanCollide=false
        o.RespectCanCollide=true
        assert(workspace:GetPartBoundsInRadius(origin,20,o)[1]==b)
        a.CanQuery=false
        assert(workspace:Raycast(origin,direction).Instance==b)
        a.CanQuery=true
        return 1
    )")) return 4;
    if(!check(*job,"overlap",R"(
        o.RespectCanCollide=false
        local box=CFrame.new(7,0,0)
        assert(#workspace:GetPartBoundsInBox(box,V(10,4,4),o)==2)
        o.MaxParts=1
        assert(#workspace:GetPartBoundsInRadius(origin,20,o)==1)
        a.Orientation=V(0,45,0)
        assert(math.abs(workspace:Raycast(origin,direction).Distance-(5-math.sqrt(2)))<0.00001)
        assert(#workspace:GetPartBoundsInRadius(V(3.5,0,0),0.1)==1)
        return 1
    )")) return 5;
    if(!check(*job,"rejections and stale handles",R"(
        assert(not pcall(ps.RegisterCollisionGroup,workspace,"X"))
        assert(not pcall(ps.RegisterCollisionGroup,ps,"Ghost"))
        assert(not pcall(workspace.Raycast,workspace,origin,direction,o))
        assert(not pcall(workspace.Spherecast,workspace,origin,-1,direction))
        assert(not pcall(function() o.MaxParts=-1 end))
        assert(not pcall(function() r.FilterDescendantsInstances=table.create(257,a) end))
        assert(r.FilterDescendantsInstances[1]==folder)
        folder:Destroy()
        assert(workspace:Raycast(origin,direction,r).Instance==b)
        assert(not pcall(function() r.FilterDescendantsInstances={a} end))
        return 1
    )")) return 6;
    if(!check(*job,"collision group lifecycle",R"(
        ps:RegisterCollisionGroup("Temporary")
        b.CollisionGroup="Temporary"
        ps:CollisionGroupSetCollidable("Temporary","Default",false)
        ps:RenameCollisionGroup("Temporary","Alpha")
        assert(b.CollisionGroup=="Alpha")
        assert(not ps:IsCollisionGroupRegistered("Temporary"))
        local groups=ps:GetRegisteredCollisionGroups()
        assert(groups[1].name=="Default" and groups[2].name=="Ghost" and groups[3].name=="Alpha")
        assert(not ps:CollisionGroupsAreCollidable("Default","Alpha"))
        assert(not workspace:Raycast(origin,direction))
        assert(not pcall(ps.RenameCollisionGroup,ps,"Default","Other"))
        assert(not pcall(ps.UnregisterCollisionGroup,ps,"Default"))
        ps:UnregisterCollisionGroup("Alpha")
        assert(b.CollisionGroup=="Default")
        assert(workspace:Raycast(origin,direction).Instance==b)
        ps:RegisterCollisionGroup("Reused")
        assert(ps:CollisionGroupsAreCollidable("Reused","Default"))
        assert(#ps:GetRegisteredCollisionGroups()==3)
        assert(not pcall(ps.UnregisterCollisionGroup,ps,"Alpha"))
        return 1
    )")) return 8;
    // Keep each execution within the normal production interrupt budget.
    for(int start=1;start<=29;start+=5) {
        std::string script="for i="+std::to_string(start)+","+std::to_string(std::min(start+4,29))+
            " do ps:RegisterCollisionGroup('Capacity'..i) end return 1";
        if(!check(*job,"registry fill",script.c_str())) return 9;
    }
    if(!check(*job,"registry capacity",R"(
        ps:CollisionGroupSetCollidable("Ghost","Reused",false)
        assert(#ps:GetRegisteredCollisionGroups()==32)
        assert(not pcall(ps.RegisterCollisionGroup,ps,"Overflow"))
        return 1
    )")) return 10;
    if(!check(*job,"registry recycling",R"(
        ps:CollisionGroupSetCollidable("Capacity15","Ghost",false)
        ps:UnregisterCollisionGroup("Capacity15")
        assert(#ps:GetRegisteredCollisionGroups()==31)
        assert(ps:GetRegisteredCollisionGroups()[18].name=="Capacity16")
        ps:RegisterCollisionGroup("Replacement")
        assert(#ps:GetRegisteredCollisionGroups()==32)
        assert(ps:GetRegisteredCollisionGroups()[18].name=="Replacement")
        assert(ps:CollisionGroupsAreCollidable("Replacement","Ghost"))
        assert(not ps:CollisionGroupsAreCollidable("Ghost","Reused"))
        return 1
    )")) return 11;
    if(!check(*job,"registry duplicate rename",R"(
        assert(not pcall(ps.RenameCollisionGroup,ps,"Replacement","Ghost"))
        assert(ps:IsCollisionGroupRegistered("Replacement"))
        assert(ps:IsCollisionGroupRegistered("Ghost"))
        return 1
    )")) return 12;
    if(!check(*job,"physical properties API",R"(
        local p=Instance.new("Part")
        p.Size=Vector3.new(1,1,1)
        assert(p.CustomPhysicalProperties==nil)
        local m=PhysicalProperties.new(500,.3,.2)
        p.CustomPhysicalProperties=m
        assert(m.Density==500 and m.Friction==.3 and m.Elasticity==.2)
        assert(p:GetMass()==500)
        assert(not pcall(PhysicalProperties.new,0,.3,.2))
        p.CustomPhysicalProperties=nil
        assert(p:GetMass()==1000)
        p:Destroy()
        return 1
    )")) return 13;
    if(!check(*job,"physical properties value safety",R"(
        local p=Instance.new("Part")
        p.Size=Vector3.new(1,1,1)
        local m=PhysicalProperties.new(250,.4,.1)
        p.CustomPhysicalProperties=m
        assert(p.CurrentPhysicalProperties.Density==250)
        assert(not pcall(function() m.Density=900 end))
        assert(not pcall(function() p.CurrentPhysicalProperties=m end))
        assert(not pcall(function() p.CustomPhysicalProperties={} end))
        assert(not pcall(PhysicalProperties.new,0/0,.4,.1))
        assert(not pcall(PhysicalProperties.new,250,math.huge,.1))
        assert(not pcall(PhysicalProperties.new,250,.4,2))
        assert(p:GetMass()==250)
        p.CustomPhysicalProperties=nil
        assert(p.CurrentPhysicalProperties.Density==1000)
        p:Destroy()
        return 1
    )")) return 14;
    // Analytic box-face fixture: the local +Y plane enters at t=10-sqrt(2).
    if(!check(*other,"rotated ray face reference",R"(
        local V=Vector3.new
        local part=Instance.new("Part",workspace)
        part.Anchored=true
        part.Size=V(4,2,6)
        part.Position=V(30,5,2)
        part.Orientation=V(0,0,45)
        local origin=V(20,5,2)
        local hit=workspace:Raycast(origin,V(10,0,0))
        local root2=math.sqrt(2)
        assert(hit and hit.Instance==part and math.abs(hit.Distance-(10-root2))<1e-6)
        assert((hit.Position-V(30-root2,5,2)).Magnitude<1e-6)
        assert((hit.Normal-V(-1/root2,1/root2,0)).Magnitude<1e-6)
        assert(not workspace:Raycast(origin,V(8,0,0)))
        part:Destroy()
        return 1
    )")) return 15;
    return check(*other,"job isolation",R"(
        assert(not game:GetService("PhysicsService"):IsCollisionGroupRegistered("Ghost"))
        return 1
    )")?0:7;
}
