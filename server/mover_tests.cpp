#include "physics_fixture.h"

int main() {
    PhysicsFixture fixture;
    if(!fixture.start()) return 1;
    if(!fixture.run("line setup",R"(
        workspace.Gravity=0
        V=Vector3.new
        U=Vector2.new
        function body(x)
            local p=Instance.new("Part",workspace)
            p.Size=V(1,1,1)
            p.CanCollide=false
            p.Position=V(x,0,0)
            return p,Instance.new("Attachment",p)
        end
        function joint(kind,a,b)
            local c=Instance.new(kind,workspace)
            c.Attachment0=a
            c.Attachment1=b
            return c
        end
        p,a=body(0)
        q,b=body(10)
        p.AssemblyLinearVelocity=V(0,0,2)
        lv=joint("LinearVelocity",a,nil)
        lv.VelocityConstraintMode=Enum.VelocityConstraintMode.Line
        lv.LineDirection=V(0,2,0)
        lv.LineVelocity=4
        lv.MaxForce=60000
        assert(not pcall(function() lv.LineDirection=V() end))
        assert(not pcall(function() lv.VelocityConstraintMode="invalid" end))
        return 1
    )") || !fixture.step(1)) return 2;
    if(!fixture.run("line projection",R"(
        assert((p.AssemblyLinearVelocity-V(0,1,2)).Magnitude<.01)
        lv.VelocityConstraintMode=Enum.VelocityConstraintMode.Plane
        lv.PrimaryTangentAxis=V(1,0,0)
        lv.SecondaryTangentAxis=V(0,1,0)
        lv.PlaneVelocity=U(5,-6)
        lv.ForceLimitMode=Enum.ForceLimitMode.PerAxis
        lv.MaxPlanarAxesForce=U(60000,120000)
        assert(lv.PlaneVelocity.X==5 and lv.MaxPlanarAxesForce.Y==120000)
        assert(not pcall(function() lv.MaxPlanarAxesForce=U(1,-1) end))
        return 1
    )") || !fixture.step(1)) return 3;
    if(!fixture.run("plane independent limits",R"(
        assert((p.AssemblyLinearVelocity-V(1,-1,2)).Magnitude<.02)
        lv.VelocityConstraintMode=Enum.VelocityConstraintMode.Vector
        lv.MaxAxesForce=V(60000,0,0)
        a.CFrame=CFrame.Angles(0,0,math.pi/2)
        lv.RelativeTo=Enum.ActuatorRelativeTo.Attachment0
        lv.VectorVelocity=V(8,0,0)
        return 1
    )") || !fixture.step(1)) return 4;
    if(!fixture.run("local force basis",R"(
        assert((p.AssemblyLinearVelocity-V(1,0,2)).Magnitude<.02)
        lv.ForceLimitsEnabled=false
        return 1
    )") || !fixture.step(1)) return 5;
    if(!fixture.run("force limits disabled",R"(
        assert((p.AssemblyLinearVelocity-V(0,8,0)).Magnitude<.02)
        lv:Destroy()
        p.AssemblyLinearVelocity=V()
        p.Position=V()
        a.CFrame=CFrame.identity
        align=joint("AlignPosition",a,b)
        align.ReactionForceEnabled=true
        align.ApplyAtCenterOfMass=true
        align.ForceLimitMode=Enum.ForceLimitMode.PerAxis
        align.ForceRelativeTo=Enum.ActuatorRelativeTo.Attachment1
        align.MaxAxesForce=V(60000,0,0)
        spin=joint("AngularVelocity",a,b)
        spin.RelativeTo=Enum.ActuatorRelativeTo.Attachment1
        spin.AngularVelocity=V(0,2,0)
        spin.ReactionTorqueEnabled=true
        spin.MaxTorque=100000
        return 1
    )") || !fixture.step(1)) return 6;
    if(!fixture.run("reaction balance",R"(
        assert((p.AssemblyLinearVelocity-V(1,0,0)).Magnitude<.01)
        assert((p.AssemblyLinearVelocity+q.AssemblyLinearVelocity).Magnitude<.01)
        assert(math.abs(p.AssemblyAngularVelocity.Y-1)<.01)
        assert((p.AssemblyAngularVelocity+q.AssemblyAngularVelocity).Magnitude<.01)
        align:Destroy()
        spin:Destroy()
        p.AssemblyAngularVelocity=V()
        q.AssemblyAngularVelocity=V()
        q.CFrame=CFrame.Angles(0,.2,0)
        orient=joint("AlignOrientation",a,b)
        orient.ReactionTorqueEnabled=true
        orient.RigidityEnabled=true
        orient.MaxTorque=0
        return 1
    )") || !fixture.step(1)) return 7;
    if(!fixture.run("rigid orientation",R"(
        assert(p.AssemblyAngularVelocity.Y>4)
        assert((p.AssemblyAngularVelocity+q.AssemblyAngularVelocity).Magnitude<.01)
        return 1
    )")) return 8;
    return 0;
}
