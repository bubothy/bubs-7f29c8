#include "job_manager.h"
int main(){
    rcc::JobManager jobs(1); auto id=jobs.create(); if(!id||!jobs.start(*id)) return 1;
    auto x=jobs.execute(*id,"p=Instance.new('Part',workspace); p.Position=Vector3.new(3,4,0); p.Size=Vector3.new(20,1,20); p.Color=Color3.fromRGB(255,0,128); return p.Position.Magnitude==5 and p.Position.Unit.X==0.6 and p.Size.X==20 and p.Color.R==1 and p.Color.B==128/255 and 1 or 0");
    if(!x||x->status||x->number!=1) return 2;
    x=jobs.execute(*id,"local v=Vector3.new(1,2,3); return v+v==v*2 and 2*v==v*2 and v*2-v==v and v/2==Vector3.new(0.5,1,1.5) and Color3.new(1,0,0)==Color3.fromRGB(255,0,0) and 1 or 0");
    if(!x||x->status||x->number!=1) return 3;
    x=jobs.execute(*id,"local function bad(f) return not pcall(f) end; return bad(function() p.Size=Vector3.new(0,1,1) end) and bad(function() p.Color=p.Position end) and bad(function() p.Position=workspace end) and bad(function() Vector3.new(0/0,0,0) end) and bad(function() Color3.fromRGB(256,0,0) end) and bad(function() local a=Vector3.new()/0 end) and bad(function() local a=Vector3.new().Unit end) and bad(function() local v=p.Position; v.X=9 end) and p.Size.X==20 and 1 or 0");
    if(!x||x->status||x->number!=1) return 4;
    return jobs.shutdown()?0:5;
    return 0;
}
