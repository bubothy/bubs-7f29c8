#include "job_manager.h"

int main() {
    rcc::JobManager jobs(1,16);
    auto id=jobs.create();
    if(!id || !jobs.start(*id)) return 1;
    auto result=jobs.execute(*id,R"lua(
        local F,V=CFrame,Vector3.new
        function near(a,b) return (a-b).Magnitude<1e-7 end
        function same(a,b)
            return a:FuzzyEq(b,1e-7)
        end
        local r=F.Angles(.3,-.7,.9)
        local f=F.new(2,3,4)*r
        local v=V(1,2,3)
        assert(F.identity==F.new() and same(f:Inverse()*f,F.identity))
        assert(near(f*v,f:PointToWorldSpace(v)) and near(f:PointToObjectSpace(f*v),v))
        assert(near(f:VectorToWorldSpace(v),r*v))
        assert(same(f:ToObjectSpace(f:ToWorldSpace(r)),r))
        local a,b=f:VectorToObjectSpace(f.RightVector,f.UpVector)
        assert(near(a,V(1,0,0)) and near(b,V(0,1,0)))
        assert(same(f,F.new(f:GetComponents())) and same(r,F.Angles(r:ToEulerAnglesXYZ())))
        assert(same(f,F.fromMatrix(f.Position,f.RightVector,f.UpVector)))
        assert(same(r,F.fromOrientation(r:ToOrientation())))
        assert(same(r,F.fromAxisAngle(r:ToAxisAngle())))
        return 1
    )lua");
    if(!result || result->status || result->number!=1) return 4;
    result=jobs.execute(*id,R"lua(
        local F,V=CFrame,Vector3.new
        local f,v=F.new(2,3,4)*F.Angles(.3,-.7,.9),V(1,2,3)
        assert(same(f+v-v,f) and same(f-f.Position,f.Rotation))
        assert(near(F.lookAt(v,v+V(0,1,0)).LookVector,V(0,1,0)))
        local quarter=F.Angles(0,0,math.pi/2)
        assert(same(F.identity:Lerp(F.Angles(0,0,math.pi),.5),quarter))
        assert(same(F.new(0,0,0,0,0,1,1),quarter))
        assert(not pcall(function() F.fromAxisAngle(V(),1) end))
        assert(not pcall(function() F.fromMatrix(v,v,v) end))
        local part=Instance.new("Part",workspace)
        part.CFrame=f
        assert(same(part.CFrame,f))
        part.Size=V(1,1,1)
        part.CFrame=F.new(0,3,0)
        local size=V(8,1,1)
        assert(#workspace:GetPartBoundsInBox(F.identity,size)==0)
        assert(workspace:GetPartBoundsInBox(quarter,size)[1]==part)
        local start=F.new(0,0,-5)
        assert(not workspace:Blockcast(start,size,V(0,0,10)))
        local hit=workspace:Blockcast(start*quarter,size,V(0,0,10))
        assert(hit.Instance==part and math.abs(hit.Distance-4)<1e-7)
        return 1
    )lua");
    if(!result || result->status || result->number!=1) return 3;
    result=jobs.execute(*id,R"lua(
        local F,V=CFrame,Vector3.new
        local x,y,z=F.Angles(.2,0,0),F.Angles(0,-.6,0),F.Angles(0,0,1.4)
        local expected={XYZ=x*y*z,XZY=x*z*y,YXZ=y*x*z,YZX=y*z*x,ZXY=z*x*y,ZYX=z*y*x}
        for key,order in pairs(Enum.RotationOrder) do
            local f=F.fromEulerAngles(.2,-.6,1.4,order)
            assert(f:FuzzyEq(expected[key],1e-9))
            local a,b,c=f:ToEulerAngles(order)
            assert(f:FuzzyEq(F.fromEulerAngles(a,b,c,order),1e-9))
        end
        local flip=F.fromRotationBetweenVectors(V(1,0,0),V(-1,0,0))
        assert(math.abs(flip:AngleBetween(F.identity)-math.pi)<1e-8)
        assert(flip:Orthonormalize():FuzzyEq(flip))
        return 1
    )lua");
    return result && result->status==0 && result->accountingOk && result->number==1 ? 0 : 2;
}
