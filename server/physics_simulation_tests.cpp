#include "physics_world.h"
int main() {
    rcc::PhysicsLibrary library;
    rcc::PhysicsWorld world(library);
    auto floor=world.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
    auto body=world.box(JPH::RVec3(0,5,0),JPH::Vec3(0.5f,0.5f,0.5f),false);
    if(!floor || !body) return 1;
    if(world.box(JPH::RVec3(0,0,0),JPH::Vec3(0,1,1),false)) return 2;
    for(int i=0;i<30;++i) if(!world.step()) return 3;
    auto p=world.position(*body);
    if(!p || p->GetY()>=4.5 || p->GetY()<=0.5) return 4;
    for(int i=0;i<270;++i) if(!world.step()) return 5;
    p=world.position(*body);
    auto fixed=world.position(*floor);
    if(!p || std::abs(p->GetY()-0.5)>0.15 || !fixed || fixed->GetY()!=-1) return 6;
    return 0;
}
