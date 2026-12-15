#include "physics_fixture.h"
int main() {
    PhysicsFixture f;
    if(!f.start()) return 1;
    if(!f.run("contact setup",R"(
        V=Vector3.new
        function part(y,fixed)
            local p=Instance.new("Part",workspace)
            p.Size=V(2,2,2)
            p.Position=V(0,y,0)
            p.Anchored=fixed
            return p
        end
        floor=part(-1,true)
        box=part(4,false)
        starts,ends,otherStarts=0,0,0
        assert(box.Touched==box.Touched and box.Touched.Fire==nil)
        conn=box.Touched:Connect(function(other)
            assert(other==floor and box:GetTouchingParts()[1]==floor)
            starts+=1
        end)
        box.TouchEnded:Connect(function(other)
            assert(other==floor)
            ends+=1
        end)
        floorConn=floor.Touched:Connect(function(other)
            assert(other==box)
            otherStarts+=1
        end)
        return 1
    )") || !f.step(180)) return 2;
    if(!f.run("resting contact",R"(
        assert(starts==1 and ends==0 and otherStarts==1)
        assert(box.Sleeping and not floor.Sleeping)
        assert(not pcall(function() box.Sleeping=false end))
        assert(box:GetTouchingParts()[1]==floor)
        box:WakeUp()
        return 1
    )") || !f.step(1)) return 3;
    if(!f.run("explicit wake",R"(
        assert(not box.Sleeping and starts==1 and ends==0)
        box.AllowSleep=false
        box.CanTouch=false
        return 1
    )") || !f.step(90)) return 4;
    if(!f.run("touch filtering",R"(
        assert(starts==1 and ends==1 and #floor:GetTouchingParts()==0)
        assert(not box.Sleeping and math.abs(box.Position.Y-1)<.1)
        box.AllowSleep=true
        box.CanTouch=true
        floorConn:Disconnect()
        return 1
    )") || !f.step(120)) return 5;
    if(!f.run("support removed",R"(
        assert(box.Sleeping and starts==2 and otherStarts==1 and ends==1)
        floor:Destroy()
        return 1
    )") || !f.step(10)) return 6;
    if(!f.run("sensor setup",R"(
        assert(not box.Sleeping and box.Position.Y<0 and #box:GetTouchingParts()==0)
        box:Destroy()
        workspace.Gravity=0
        sensor=part(0,true)
        sensor.CanCollide=false
        probe=part(4,false)
        probe.AssemblyLinearVelocity=V(0,-10,0)
        enter,leave=0,0
        sensor.Touched:Connect(function(hit) assert(hit==probe) enter+=1 end)
        sensor.TouchEnded:Connect(function(hit) assert(hit==probe) leave+=1 end)
        return 1
    )") || !f.step(60)) return 7;
    if(!f.run("sensor passage",R"(
        assert(not conn:IsConnected())
        assert(enter==1 and leave==1 and probe.Position.Y < -5)
        probe.AssemblyLinearVelocity=V()
        return 1
    )") || !f.step(90)) return 8;
    if(!f.run("impulse wake",R"(
        assert(probe.Sleeping)
        probe:ApplyImpulse(V(8000,0,0))
        return 1
    )") || !f.step(1)) return 9;
    if(!f.run("impulse response",R"(
        assert(not probe.Sleeping and probe.AssemblyLinearVelocity.X>.9)
        return 1
    )")) return 10;
    return 0;
}
