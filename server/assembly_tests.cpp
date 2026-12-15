#include "engine_clock.h"
#include "world_physics.h"
#include <iostream>

int main() {
    rcc::PhysicsLibrary library;
    rcc::JobManager jobs(1);
    auto job=jobs.create();
    rcc::EngineClock clock(jobs);
    if(!job || !jobs.start(*job) || !clock.attach(*job)) return 1;
    auto& model=*jobs.world(*job);
    rcc::WorldPhysics simulation(library,model);
    auto run=[&](const char* label,const char* source) {
        auto result=jobs.execute(*job,source);
        if(result && result->status==0 && result->number==1 && result->accountingOk) return true;
        std::cerr<<"Script failed in "<<label<<'\n';
        return false;
    };
    auto tick=[&](int count) {
        while(count-->0) {
            auto report=clock.advance(clock.step,[&](auto id,auto& world) {
                return id==*job && &world==&model && simulation.step();
            });
            if(!report || report->delivered!=1 || report->simulationFailed) return false;
        }
        return true;
    };
    if(!run("constraint lifecycle",R"(
        workspace.Gravity=0
        V=Vector3.new
        function part(x,y)
            local p=Instance.new("Part",workspace)
            p.Size=V(1,1,1)
            p.Position=V(x,y,0)
            return p
        end
        function joint(kind,a,b)
            local w=Instance.new(kind)
            w.Part0=a
            w.Part1=b
            assert(not w.Active)
            w.Parent=workspace
            assert(w.Active)
            return w
        end
        a=part(-2,0)
        b=part(0,0)
        c=part(2,0)
        ab=joint("WeldConstraint",a,b)
        bc=joint("WeldConstraint",b,c)
        ab.Name="Connector"
        assert(ab.ClassName=="WeldConstraint" and ab:IsA("WeldConstraint"))
        assert(ab.Part0==a and ab.Part1==b and ab.Enabled)
        assert(not pcall(function() ab.Part0=b end))
        assert(not pcall(function() ab.Part0=workspace end))
        assert(not pcall(function() ab.Active=false end))
        assert(ab.Part0==a)
        assert(#a:GetConnectedParts()==1 and #a:GetConnectedParts(true)==2)
        assert(c:GetRootPart()==a and b.AssemblyRootPart==a)
        assert(c.AssemblyMass==3000 and a:GetMass()==1000)
        assert(b.AssemblyCenterOfMass==V())
        b.RootPriority=5
        assert(c.AssemblyRootPart==b)
        assert(not pcall(function() b.RootPriority=128 end))
        c.Anchored=true
        assert(a.AssemblyRootPart==c and a.AssemblyMass==math.huge)
        c.Anchored=false
        b.RootPriority=0
        c.AssemblyLinearVelocity=V(1,0,0)
        assert(a.AssemblyLinearVelocity.X==1)
        c.AssemblyLinearVelocity=V()
        c.AssemblyAngularVelocity=V(0,0,1)
        assert(b:GetVelocityAtPosition(V(2,0,0)).Y==2)
        assert(not pcall(function() a.AssemblyAngularVelocity=V(0,0,9999) end))
        assert(a.AssemblyAngularVelocity.Z==1)
        c.AssemblyAngularVelocity=V()
        ca=joint("WeldConstraint",c,a)
        duplicate=joint("WeldConstraint",b,a)
        c:ApplyImpulse(V(0,3000,0))
        return 1
    )") || !tick(6)) return 2;
    if(!run("cyclic weld and mass distribution",R"(
        assert(math.abs(a.Position.Y-0.1)<0.002)
        assert(math.abs(c.Position.Y-a.Position.Y)<0.001)
        assert(math.abs(c.AssemblyAngularVelocity.Z)<0.001)
        ca:Destroy()
        duplicate:Destroy()
        ab.Enabled=false
        assert(not ab.Active,"active")
        assert(#a:GetConnectedParts(true)==0,"connected")
        assert(c.AssemblyRootPart==b and b.AssemblyMass==2000)
        bc.Part0=nil
        assert(not bc.Active and bc.Part0==nil)
        bc.Part0=b
        bc.Parent=game:GetService("ServerStorage")
        assert(not bc.Active)
        bc.Parent=workspace
        assert(bc.Active)
        b.Anchored=true
        workspace.Gravity=60
        return 1
    )") || !tick(12)) return 3;
    if(!run("release and destroy",R"(
        assert(a.Position.Y < -0.8 and math.abs(c.Position.Y-0.1)<0.03)
        b:Destroy()
        assert(bc.Part0==nil and not bc.Active and c.AssemblyRootPart==c)
        assert(not pcall(function() bc.Part0=b end))
        return 1
    )") || !tick(12)) return 4;
    if(!run("pair exclusions",R"(
        assert(c.Position.Y < -0.8)
        floor=part(20,0)
        floor.Anchored=true
        ghost=part(20,2)
        other=part(23,2)
        support=part(23,0)
        support.Anchored=true
        skip=joint("NoCollisionConstraint",floor,ghost)
        assert(skip:IsA("NoCollisionConstraint") and #ghost:GetConnectedParts(true)==0)
        return 1
    )") || !tick(30)) return 5;
    if(!run("restore contact",R"(
        assert(ghost.Position.Y < -3 and math.abs(other.Position.Y-1)<0.1)
        skip.Enabled=false
        ghost.Position=V(20,2,0)
        ghost.AssemblyLinearVelocity=V()
        return 1
    )") || !tick(30)) return 6;
    if(!run("off-center impulse",R"(
        assert(math.abs(ghost.Position.Y-1)<0.1)
        workspace.Gravity=0
        p=part(40,0)
        p:ApplyImpulseAtPosition(V(0,1000,0),V(41,0,0))
        assert(not pcall(function() p:ApplyAngularImpulse(V(0,0,1e13)) end))
        return 1
    )") || !tick(1)) return 7;
    if(!run("angular impulse",R"(
        assert(math.abs(p.AssemblyLinearVelocity.Y-1)<0.01)
        assert(p.AssemblyAngularVelocity.Z>5)
        p:ApplyAngularImpulse(V(0,0,-1000))
        return 1
    )") || !tick(1)) return 8;
    if(!run("angular response",R"(
        assert(math.abs(p.AssemblyAngularVelocity.Z)<0.02)
        return 1
    )")) return 9;
    return 0;
}
