#include "physics_world.h"
int main() {
    rcc::PhysicsLibrary library;
    rcc::PhysicsWorld world(library);
    auto floor=world.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
    auto body=world.box(JPH::RVec3(0,5,0),JPH::Vec3(0.5f,0.5f,0.5f),false);
    if(!floor || !body) return 1;
    if(world.box(JPH::RVec3(0,0,0),JPH::Vec3(0,1,1),false)) return 2;
    for(int i=0;i<6;++i) if(!world.step()) return 3;
    auto p=world.position(*body);
    if(!p || p->GetY()>=4.5 || p->GetY()<=0.5) return 4;
    for(int i=0;i<294;++i) if(!world.step()) return 5;
    p=world.position(*body);
    auto fixed=world.position(*floor);
    if(!p || std::abs(p->GetY()-0.5)>0.15 || !fixed || fixed->GetY()!=-1) return 6;
    {
        rcc::PhysicsWorld grouped(library);
        if(!grouped.configureCollision(0,1,false) || grouped.configureCollision(32,0,false)) return 30;
        auto ground=grouped.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
        auto falling=grouped.box(JPH::RVec3(0,5,0),JPH::Vec3(.5,.5,.5),false,true,JPH::Quat::sIdentity(),1);
        if(!ground || !falling || grouped.configureCollision(0,1,true)) return 31;
        for(int i=0;i<30;++i) if(!grouped.step()) return 32;
        auto pos=grouped.position(*falling);
        if(!pos || pos->GetY()>-2) return 33;
    }
    {
        rcc::PhysicsWorld materials(library);
        using M=rcc::PhysicsWorld::Material;
        auto make=[&](float x,M m) { return materials.box(JPH::RVec3(x,5,0),JPH::Vec3(.5f,.5f,.5f),false,true,JPH::Quat::sIdentity(),0,m); };
        if(make(0,M{0,.2f,0}) || make(0,M{1,-1,0}) || make(0,M{1,.2f,2})) return 40;
        auto light=make(0,M{10,.2f,0});
        auto heavy=make(5,M{20,.2f,0});
        if(!light || !heavy) return 41;
        if(!materials.applyLoads(*light,JPH::Vec3(10,0,0),JPH::Vec3::sZero()) ||
           !materials.applyLoads(*heavy,JPH::Vec3(10,0,0),JPH::Vec3::sZero())) return 42;
        auto a=materials.velocity(*light), b=materials.velocity(*heavy);
        if(!a || !b || std::abs(a->GetX()-1.0f)>.001f || std::abs(b->GetX()-.5f)>.001f) return 43;
    }
    return 0;
}
