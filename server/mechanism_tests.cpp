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
    rcc::WorldPhysics world(library,model);
    auto run=[&](const char* label,const char* source) {
        auto r=jobs.execute(*job,source);
        if(r && !r->status && r->accountingOk && r->number==1) return true;
        std::cerr<<label<<" failed "<<(r?r->category:"job unavailable")<<" value "<<(r?r->number.value_or(-1):-1)<<'\n';
        return false;
    };
    auto step=[&](int ticks) {
        for(int i=0;i<ticks;++i) {
            auto report=clock.advance(clock.step,[&](auto id,auto& w) {
                return id==*job && &w==&model && world.step();
            });
            if(!report || report->delivered!=1 || report->simulationFailed) return false;
        }
        return true;
    };
    if(!run("attachment space",R"(
        workspace.Gravity=0
        V=Vector3.new
        F=CFrame
        function body(x,y,fixed)
            local p=Instance.new("Part",workspace)
            p.Size=V(1,1,1)
            p.CanCollide=false
            p.Anchored=fixed or false
            p.Position=V(x,y,0)
            return p,Instance.new("Attachment",p)
        end
        function joint(kind,a,b)
            local j=Instance.new(kind,workspace)
            j.Attachment0=a
            j.Attachment1=b
            return j
        end
        base,a=body(0,0,true)
        base.CFrame=F.new(2,0,0)*F.Angles(0,0,math.pi/2)
        a.Position=V(1,0,0)
        assert((a.WorldPosition-V(2,1,0)).Magnitude<1e-7)
        a.WorldCFrame=F.new(0,0,0)
        assert(a.WorldCFrame:FuzzyEq(F.identity))
        assert(a:IsA("Attachment") and a.ClassName=="Attachment")
        assert(not pcall(function() a.Axis=V() end))
        base.CFrame=F.identity
        a.CFrame=F.identity
        return 1
    )")) return 2;
    if(!run("motor",R"(
        rotor,b=body(0,0,false)
        hinge=joint("HingeConstraint",a,b)
        hinge.Name="Pivot"
        assert(hinge:IsA("Constraint") and hinge.ClassName=="HingeConstraint")
        assert(hinge.Active and hinge.Attachment1==b and a:GetConstraints()[1]==hinge)
        assert(not pcall(function() hinge.Attachment1=rotor end))
        assert(not pcall(function() hinge.Attachment1=a end))
        hinge.LowerAngle=-20
        hinge.UpperAngle=30
        hinge.LimitsEnabled=true
        assert(not pcall(function() hinge.LowerAngle=35 end))
        hinge.ActuatorType=Enum.ActuatorType.Motor
        hinge.AngularVelocity=2
        hinge.MotorMaxTorque=1e6
        return 1
    )") || !step(40)) return 3;
    if(!run("hinge limit",R"(
        if math.abs(hinge.CurrentAngle-30)>2 then return hinge.CurrentAngle end
        assert(rotor.Position.Magnitude<0.01)
        hinge.ActuatorType=Enum.ActuatorType.Servo
        hinge.TargetAngle=-10
        hinge.AngularSpeed=3
        hinge.ServoMaxTorque=1e6
        return 1
    )") || !step(60)) return 4;
    if(!run("servo",R"(
        if math.abs(hinge.CurrentAngle+10)>1 then return hinge.CurrentAngle end
        b:Destroy()
        assert(not hinge.Active and hinge.Attachment1==nil)
        block,c=body(5,0,false)
        spring=joint("SpringConstraint",a,c)
        spring.FreeLength=2
        spring.MaxLength=6
        spring.MinLength=1
        spring.LimitsEnabled=true
        spring.Stiffness=100000
        spring.Damping=20000
        spring.MaxForce=1e6
        assert(not pcall(function() spring.Stiffness=-1 end))
        return 1
    )") || !step(90)) return 5;
    if(!run("spring settling",R"(
        if math.abs(spring.CurrentLength-2)>.02 then return spring.CurrentLength end
        spring.Enabled=false
        block.Position=V(8,0,0)
        block.AssemblyLinearVelocity=V()
        return 1
    )") || !step(5)) return 6;
    if(!run("disabled spring",R"(
        assert(math.abs(spring.CurrentLength-8)<.01)
        spring.Stiffness=0
        spring.Damping=0
        spring.Enabled=true
        return 1
    )") || !step(20)) return 7;
    if(!run("distance stop",R"(
        assert(spring.CurrentLength<=6.05 and spring.CurrentLength>=.95)
        spring:Destroy()
        block:Destroy()
        p,d=body(10,0,false)
        d.CFrame=F.Angles(0,0,math.pi/2)
        force=joint("VectorForce",d,nil)
        force.RelativeTo=Enum.ActuatorRelativeTo.Attachment0
        force.Force=V(60000,0,0)
        force.ApplyAtCenterOfMass=true
        return 1
    )") || !step(1)) return 8;
    if(!run("local force",R"(
        assert((p.AssemblyLinearVelocity-V(0,1,0)).Magnitude<.01)
        force.RelativeTo=Enum.ActuatorRelativeTo.Attachment1
        assert(not force.Active)
        force.Attachment1=a
        assert(force.Active)
        return 1
    )") || !step(1)) return 13;
    if(!run("second reference frame",R"(
        assert((p.AssemblyLinearVelocity-V(1,1,0)).Magnitude<.02)
        force.Enabled=false
        linear=joint("LinearVelocity",d,nil)
        linear.VectorVelocity=V(3,0,0)
        linear.RelativeTo=Enum.ActuatorRelativeTo.World
        linear.MaxForce=1e6
        spin=joint("AngularVelocity",d,nil)
        spin.AngularVelocity=V(0,0,2)
        spin.MaxTorque=1e6
        return 1
    )") || !step(12)) return 9;
    if(!run("velocity targets",R"(
        assert((p.AssemblyLinearVelocity-V(3,0,0)).Magnitude<.01)
        assert(math.abs(p.AssemblyAngularVelocity.Z-2)<.01)
        spin:Destroy()
        linear:Destroy()
        d.CFrame=F.identity
        pos=joint("AlignPosition",d,nil)
        assert(not pos.Active)
        pos.Mode=Enum.PositionAlignmentMode.OneAttachment
        pos.MaxForce=1e7
        pos.Position=V(15,1,0)
        rot=joint("AlignOrientation",d,nil)
        rot.Mode=Enum.OrientationAlignmentMode.OneAttachment
        rot.MaxTorque=1e7
        rot.CFrame=F.Angles(0,.75,0)
        return 1
    )") || !step(90)) return 10;
    if(!run("world alignment",R"(
        assert((p.Position-pos.Position).Magnitude<.02)
        assert(p.CFrame:AngleBetween(rot.CFrame)<.01)
        pos.Attachment1=a
        rot.Attachment1=a
        pos.Mode=Enum.PositionAlignmentMode.TwoAttachment
        rot.Mode=Enum.OrientationAlignmentMode.TwoAttachment
        base.CFrame=F.new(8,2,0)*F.Angles(.2,.1,.3)
        return 1
    )") || !step(90)) return 11;
    if(!run("two attachment alignment",R"(
        assert(d.WorldCFrame:FuzzyEq(a.WorldCFrame,.02))
        a.Parent=game:GetService("ServerStorage")
        assert(not pos.Active and not rot.Active)
        d:Destroy()
        assert(rot.Attachment0==nil)
        return 1
    )") || !step(1)) return 12;
    return 0;
}
