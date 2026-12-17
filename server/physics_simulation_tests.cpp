#include <limits>
#include "physics_world.h"
#include <algorithm>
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
    // Compare material response under identical contact conditions.
    {
        rcc::PhysicsWorld contacts(library);
        using M=rcc::PhysicsWorld::Material;
        auto make=[&](float x,float friction,float bounce,bool fixed) {
            return contacts.box(JPH::RVec3(x,fixed?-1:5,0),
                fixed?JPH::Vec3(4,1,4):JPH::Vec3(.5f,.5f,.5f),
                fixed,true,JPH::Quat::sIdentity(),0,M{1000,friction,bounce});
        };
        auto floorA=make(-10,0,0,true), floorB=make(10,0,.9f,true);
        auto a=make(-10,0,0,false), b=make(10,0,.9f,false);
        if(!floorA || !floorB || !a || !b) return 44;
        float reboundA=0,reboundB=0;
        for(int i=0;i<40;++i) {
            if(!contacts.step()) return 45;
            auto va=contacts.velocity(*a), vb=contacts.velocity(*b);
            if(!va || !vb) return 46;
            reboundA=std::max(reboundA,va->GetY());
            reboundB=std::max(reboundB,vb->GetY());
        }
        if(reboundB<5 || reboundB<reboundA+5) return 47;
    }
    // Identical sliding bodies should decelerate differently on rough surfaces.
    {
        rcc::PhysicsWorld sliding(library);
        using M=rcc::PhysicsWorld::Material;
        auto make=[&](float z,float friction,bool fixed) {
            return sliding.box(JPH::RVec3(0,fixed?-1:.5f,z),
                fixed?JPH::Vec3(40,1,4):JPH::Vec3(.5f,.5f,.5f),
                fixed,true,JPH::Quat::sIdentity(),0,M{1000,friction,0});
        };
        auto floorA=make(-10,0,true), floorB=make(10,1,true);
        auto a=make(-10,0,false), b=make(10,1,false);
        if(!floorA || !floorB || !a || !b) return 48;
        if(!sliding.velocity(*a,JPH::Vec3(20,0,0)) ||
           !sliding.velocity(*b,JPH::Vec3(20,0,0))) return 49;
        for(int i=0;i<30;++i) if(!sliding.step()) return 50;
        auto va=sliding.velocity(*a), vb=sliding.velocity(*b);
        auto pa=sliding.position(*a), pb=sliding.position(*b);
        if(!va || !vb || !pa || !pb) return 51;
        if(va->GetX()<15 || std::abs(vb->GetX())>va->GetX()-5 ||
           pa->GetX()<pb->GetX()+2) return 52;
    }
    // Native sphere geometry: validation, density response and resting contact.
    {
        rcc::PhysicsWorld spheres(library);
        using M=rcc::PhysicsWorld::Material;
        if(spheres.sphere(JPH::RVec3(0,5,0),0,false) ||
           spheres.sphere(JPH::RVec3(0,5,0),-1,false)) return 53;
        auto ground=spheres.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
        auto ball=spheres.sphere(JPH::RVec3(0,5,0),1,false,true,JPH::Quat::sIdentity(),0,M{10,.2f,0});
        if(!ground || !ball) return 54;
        if(!spheres.applyLoads(*ball,JPH::Vec3(41.887902f,0,0),JPH::Vec3::sZero())) return 55;
        auto v=spheres.velocity(*ball);
        if(!v || std::abs(v->GetX()-1)>0.01) return 56;
        if(!spheres.velocity(*ball,JPH::Vec3::sZero())) return 57;
        for(int i=0;i<300;++i) if(!spheres.step()) return 58;
        auto pos=spheres.position(*ball);
        if(!pos || std::abs(pos->GetY()-1)>0.15) return 59;
    }
    // Native cylinder: dimension validation, density response and upright contact.
    {
        rcc::PhysicsWorld cylinders(library);
        using M=rcc::PhysicsWorld::Material;
        if(cylinders.cylinder(JPH::RVec3(0,5,0),0,1,false) ||
           cylinders.cylinder(JPH::RVec3(0,5,0),1,0,false)) return 60;
        auto ground=cylinders.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
        auto body=cylinders.cylinder(JPH::RVec3(0,5,0),1,1,false,true,JPH::Quat::sIdentity(),0,M{10,.2f,0});
        if(!ground || !body) return 61;
        if(!cylinders.applyLoads(*body,JPH::Vec3(62.831853f,0,0),JPH::Vec3::sZero())) return 62;
        auto v=cylinders.velocity(*body);
        if(!v || std::abs(v->GetX()-1)>0.02f) return 63;
        if(!cylinders.velocity(*body,JPH::Vec3::sZero())) return 64;
        for(int i=0;i<300;++i) if(!cylinders.step()) return 65;
        auto pos=cylinders.position(*body);
        if(!pos || std::abs(pos->GetY()-1)>0.15) return 66;
    }
    // Native capsule: cylindrical half-height excludes hemispherical ends.
    {
        rcc::PhysicsWorld capsules(library);
        using M=rcc::PhysicsWorld::Material;
        if(capsules.capsule(JPH::RVec3(0,5,0),0,1,false) ||
           capsules.capsule(JPH::RVec3(0,5,0),1,0,false)) return 67;
        auto ground=capsules.box(JPH::RVec3(0,-1,0),JPH::Vec3(20,1,20),true);
        auto body=capsules.capsule(JPH::RVec3(0,5,0),1,1,false,true,JPH::Quat::sIdentity(),0,M{10,.2f,0});
        if(!ground || !body) return 68;
        if(!capsules.applyLoads(*body,JPH::Vec3(104.719755f,0,0),JPH::Vec3::sZero())) return 69;
        auto v=capsules.velocity(*body);
        if(!v || std::abs(v->GetX()-1)>0.02f) return 70;
        if(!capsules.velocity(*body,JPH::Vec3::sZero())) return 71;
        auto hit=capsules.raycast(JPH::RVec3(0,10,0),JPH::Vec3(0,-10,0));
        if(!hit || hit->body!=*body || std::abs(hit->fraction-.3f)>.01f) return 72;
    }
    // Convex hull of a unit cube, with explicit material density.
    {
        rcc::PhysicsWorld hulls(library);
        JPH::Array<JPH::Vec3> points;
        for(float x : {-.5f,.5f}) for(float y : {-.5f,.5f}) for(float z : {-.5f,.5f})
            points.push_back(JPH::Vec3(x,y,z));
        if(hulls.convex(JPH::RVec3(0,5,0),{},false)) return 73;
        JPH::Array<JPH::Vec3> excessive(65,JPH::Vec3::sZero());
        if(hulls.convex(JPH::RVec3(0,5,0),excessive,false)) return 78;
        auto invalid=points;
        invalid[0]=JPH::Vec3(10001,0,0);
        if(hulls.convex(JPH::RVec3(0,5,0),invalid,false)) return 79;
        if(hulls.convex(JPH::RVec3(0,5,0),points,false,true,JPH::Quat::sIdentity(),32)) return 80;
        if(hulls.convex(JPH::RVec3(0,5,0),points,false,true,JPH::Quat::sIdentity(),0,rcc::PhysicsWorld::Material{0,.2f,0})) return 81;
        auto body=hulls.convex(JPH::RVec3(0,5,0),points,false,true,JPH::Quat::sIdentity(),0,rcc::PhysicsWorld::Material{10,.2f,0});
        if(!body) return 74;
        if(!hulls.applyLoads(*body,JPH::Vec3(10,0,0),JPH::Vec3::sZero())) return 75;
        auto v=hulls.velocity(*body);
        if(!v || std::abs(v->GetX()-1)>.02f) return 76;
        auto hit=hulls.raycast(JPH::RVec3(0,10,0),JPH::Vec3(0,-10,0));
        if(!hit || hit->body!=*body || std::abs(hit->fraction-.45f)>.01f) return 77;
    }
    // Shape-specific raycasts must not report a bounding-box corner as solid.
    {
        rcc::PhysicsWorld queries(library);
        auto ball=queries.sphere(JPH::RVec3(0,0,0),1,true);
        auto cylinder=queries.cylinder(JPH::RVec3(5,0,0),1,1,true);
        if(!ball || !cylinder) return 82;
        if(queries.raycast(JPH::RVec3(.9f,.9f,-3),JPH::Vec3(0,0,6))) return 83;
        if(queries.raycast(JPH::RVec3(5.9f,3,.9f),JPH::Vec3(0,-6,0))) return 84;
        auto a=queries.raycast(JPH::RVec3(0,0,-3),JPH::Vec3(0,0,6));
        auto b=queries.raycast(JPH::RVec3(5,3,0),JPH::Vec3(0,-6,0));
        if(!a || a->body!=*ball || std::abs(a->fraction-1.0f/3)>.01f) return 85;
        if(!b || b->body!=*cylinder || std::abs(b->fraction-1.0f/3)>.01f) return 86;
    }
    // Rounded capsule ends and non-box convex hulls reject empty AABB corners.
    {
        rcc::PhysicsWorld queries(library);
        auto capsule=queries.capsule(JPH::RVec3(0,0,0),1,1,true);
        JPH::Array<JPH::Vec3> points;
        for(auto p : {JPH::Vec3(0,0,0),JPH::Vec3(2,0,0),JPH::Vec3(0,2,0),JPH::Vec3(0,0,2)})
            points.push_back(p);
        auto hull=queries.convex(JPH::RVec3(5,0,0),points,true);
        if(!capsule || !hull) return 87;
        if(queries.raycast(JPH::RVec3(.9f,1.9f,-3),JPH::Vec3(0,0,6))) return 88;
        if(queries.raycast(JPH::RVec3(6.5f,1.5f,-3),JPH::Vec3(0,0,6))) return 89;
        auto a=queries.raycast(JPH::RVec3(0,3,0),JPH::Vec3(0,-6,0));
        auto b=queries.raycast(JPH::RVec3(5.5f,.5f,-3),JPH::Vec3(0,0,6));
        if(!a || a->body!=*capsule || std::abs(a->fraction-1.0f/6)>.01f) return 90;
        if(!b || b->body!=*hull || std::abs(b->fraction-.5f)>.01f) return 91;
    }
    // Invalid native velocity writes must not poison simulation state.
    {
        rcc::PhysicsWorld world(library);
        auto body=world.sphere(JPH::RVec3(0,5,0),1,false);
        if(!body) return 92;
        const float nan=std::numeric_limits<float>::quiet_NaN();
        const float inf=std::numeric_limits<float>::infinity();
        if(!world.velocity(*body,JPH::Vec3(1,2,3)) ||
           !world.angularVelocity(*body,JPH::Vec3(0,1,0))) return 93;
        if(world.velocity(*body,JPH::Vec3(nan,0,0)) ||
           world.angularVelocity(*body,JPH::Vec3(0,inf,0))) return 94;
        auto v=world.velocity(*body);
        auto w=world.angularVelocity(*body);
        if(!v || !w || std::abs(v->GetX()-1)>.001f ||
           std::abs(w->GetY()-1)>.001f) return 95;
        if(!world.step()) return 96;
    }
    // All shape factories share the rotation validation boundary.
    {
        rcc::PhysicsWorld world(library);
        const JPH::Quat zero(0,0,0,0);
        const JPH::Quat invalid(0,0,0,std::numeric_limits<float>::quiet_NaN());
        const JPH::RVec3 p(0,5,0);
        if(world.box(p,JPH::Vec3(1,1,1),false,true,zero) ||
           world.sphere(p,1,false,true,invalid) ||
           world.cylinder(p,1,1,false,true,zero) ||
           world.capsule(p,1,1,false,true,invalid)) return 97;
        JPH::Array<JPH::Vec3> points;
        for(float x : {-.5f,.5f}) for(float y : {-.5f,.5f}) for(float z : {-.5f,.5f})
            points.push_back(JPH::Vec3(x,y,z));
        if(world.convex(p,points,false,true,zero)) return 98;
        if(!world.sphere(p,1,false,true,JPH::Quat::sIdentity()) || !world.step()) return 99;
    }
    // Clearing exclusions must restore collision for existing bodies.
    {
        rcc::PhysicsWorld world(library);
        auto floor=world.box(JPH::RVec3(0,-1,0),JPH::Vec3(5,1,5),true);
        auto ball=world.sphere(JPH::RVec3(0,5,0),1,false);
        if(!floor || !ball) return 100;
        if(!world.setPairExclusions({{*floor,*ball}})) return 106;
        if(world.setPairExclusions({{*floor,*floor}}) ||
           world.setPairExclusions({{*floor,JPH::BodyID{}}})) return 107;
        // Prove the exclusion actually takes effect before testing its removal.
        for(int i=0;i<30;++i) if(!world.step()) return 103;
        auto excluded=world.position(*ball);
        if(!excluded || excluded->GetY()>-2) return 104;
        // Use a fresh pair to verify restoration without relying on teleportation.
        auto second=world.sphere(JPH::RVec3(2,5,0),1,false);
        if(!second) return 105;
        if(!world.setPairExclusions({{*floor,*second}}) || !world.setPairExclusions({})) return 108;
        for(int i=0;i<180;++i) if(!world.step()) return 101;
        auto p=world.position(*second);
        if(!p || std::abs(p->GetY()-1)>.15f) return 102;
    }
    // Removed body IDs must not mutate the collision filter or replacement bodies.
    {
        rcc::PhysicsWorld world(library);
        auto a=world.sphere(JPH::RVec3(0,5,0),1,false);
        auto b=world.sphere(JPH::RVec3(5,5,0),1,false);
        if(!a || !b || !world.remove(*a)) return 109;
        auto replacement=world.sphere(JPH::RVec3(0,5,0),1,false);
        if(!replacement || world.setPairExclusions({{*a,*b}})) return 110;
        if(!world.setPairExclusions({{*replacement,*b}}) || !world.setPairExclusions({}) || !world.step()) return 111;
    }
    return 0;
}
