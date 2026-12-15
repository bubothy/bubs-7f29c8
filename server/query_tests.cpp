#include "job_manager.h"
#include <iostream>

int main() {
    rcc::JobManager jobs(2);
    auto job=jobs.create(),other=jobs.create();
    if(!job || !other || !jobs.start(*job) || !jobs.start(*other)) return 1;
    auto check=[&](auto id,const char* label,const char* script) {
        auto result=jobs.execute(id,script);
        if(result && !result->status && result->number==1 && result->accountingOk) return true;
        std::cerr<<label<<" failed\n";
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
        ps:RenameCollisionGroup("Temporary","Renamed")
        assert(b.CollisionGroup=="Renamed")
        assert(not ps:IsCollisionGroupRegistered("Temporary"))
        assert(not ps:CollisionGroupsAreCollidable("Default","Renamed"))
        assert(not workspace:Raycast(origin,direction))
        assert(not pcall(ps.RenameCollisionGroup,ps,"Default","Other"))
        assert(not pcall(ps.UnregisterCollisionGroup,ps,"Default"))
        ps:UnregisterCollisionGroup("Renamed")
        assert(b.CollisionGroup=="Default")
        assert(workspace:Raycast(origin,direction).Instance==b)
        ps:RegisterCollisionGroup("Reused")
        assert(ps:CollisionGroupsAreCollidable("Reused","Default"))
        assert(#ps:GetRegisteredCollisionGroups()==3)
        assert(not pcall(ps.UnregisterCollisionGroup,ps,"Renamed"))
        -- Exhaust and recycle the registry without disturbing surviving rules.
        ps:CollisionGroupSetCollidable("Ghost","Reused",false)
        for i=1,29 do ps:RegisterCollisionGroup("Capacity"..i) end
        assert(#ps:GetRegisteredCollisionGroups()==32)
        assert(not pcall(ps.RegisterCollisionGroup,ps,"Overflow"))
        ps:CollisionGroupSetCollidable("Capacity15","Ghost",false)
        ps:UnregisterCollisionGroup("Capacity15")
        assert(#ps:GetRegisteredCollisionGroups()==31)
        ps:RegisterCollisionGroup("Replacement")
        assert(#ps:GetRegisteredCollisionGroups()==32)
        assert(ps:CollisionGroupsAreCollidable("Replacement","Ghost"))
        assert(not ps:CollisionGroupsAreCollidable("Ghost","Reused"))
        assert(not pcall(ps.RenameCollisionGroup,ps,"Replacement","Ghost"))
        assert(ps:IsCollisionGroupRegistered("Replacement"))
        assert(ps:IsCollisionGroupRegistered("Ghost"))
        return 1
    )")) return 8;
    return check(*other,"job isolation",R"(
        assert(not game:GetService("PhysicsService"):IsCollisionGroupRegistered("Ghost"))
        return 1
    )")?0:7;
}
