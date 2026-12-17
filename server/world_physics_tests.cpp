#include <cmath>
#include <limits>
#include "engine_clock.h"
#include "world_physics.h"
int main(){
    rcc::PhysicsLibrary lib;
    rcc::DataModel model(32);
    auto w=model.getService("Workspace");
    if(!w) return 1;
    auto floor=model.create(rcc::DataModel::Kind::part,"Floor",*w);
    auto box=model.create(rcc::DataModel::Kind::part,"Box",*w);
    if(!floor||!box) return 2;
    using V=rcc::DataModel::Vector3;
    if(!model.setProperty(*floor,"Anchored",true)||!model.setProperty(*floor,"Size",V{40,2,40})||
       !model.setProperty(*floor,"Position",V{0,-1,0})||!model.setProperty(*box,"Size",V{1,1,1})||
       !model.setProperty(*box,"Position",V{0,5,0})) return 3;
    rcc::WorldPhysics bridge(lib,model);
    for(int i=0;i<180;++i) if(!bridge.step()) return 4;
    if(std::abs(model.get(*box)->part.position.y-0.5)>0.15) return 5;
    auto hit=bridge.raycast(V{10,10,0},V{0,-20,0});
    if(!hit || hit->instance!=*floor || std::abs(hit->distance-10)>0.1) return 24;
    if(std::abs(hit->normal.y-1)>0.01 || std::abs(hit->normal.x)>0.01 || std::abs(hit->normal.z)>0.01) return 30;
    rcc::WorldPhysics::RayOptions excluded;
    excluded.roots.push_back(*floor);
    if(bridge.raycast(V{10,10,0},V{0,-20,0},excluded)) return 40;
    excluded.include=true;
    if(!bridge.raycast(V{10,10,0},V{0,-20,0},excluded)) return 41;
    excluded.roots.clear();
    if(bridge.raycast(V{10,10,0},V{0,-20,0},excluded)) return 42;
    if(bridge.raycast(V{10,10,0},V{0,20,0}) || bridge.raycast(V{0,0,0},V{0,0,0})) return 25;
    if(!model.setProperty(*floor,"CanCollide",false)||!model.setProperty(*floor,"CanQuery",false)) return 26;
    if(bridge.raycast(V{10,10,0},V{0,-20,0})) return 27;
    if(!model.setProperty(*floor,"CanQuery",true)) return 28;
    if(!bridge.raycast(V{10,10,0},V{0,-20,0})) return 29;
    if(!model.destroy(*floor)||!model.setProperty(*w,"Gravity",0.0)||!bridge.step()) return 6;
    if(!model.setProperty(*box,"Position",V{0,10,0})||!bridge.step()) return 7;
    if(std::abs(model.get(*box)->part.position.y-10)>0.01) return 8;
    if(!model.setProperty(*box,"CanCollide",false)||!model.setProperty(*w,"Gravity",196.2)) return 9;
    for(int i=0;i<6;++i) if(!bridge.step()) return 10;
    if(model.get(*box)->part.position.y>=9.5) return 11;
    if(!model.setProperty(*w,"Gravity",0.0)||!model.setProperty(*box,"AssemblyLinearVelocity",V{12,0,0})) return 12;
    if(!bridge.step()||model.get(*box)->part.position.x<0.1) return 13;
    if(!model.setProperty(*box,"CanCollide",true)||!bridge.step()) return 14;
    if(model.get(*box)->part.velocity.x<10) return 15;
    if(!model.setProperty(*box,"AssemblyAngularVelocity",V{0,3,0})||!bridge.step()) return 16;
    if(model.get(*box)->part.angularVelocity.y<2) return 17;
    if(!model.setProperty(*box,"CanCollide",false)||!bridge.step()) return 18;
    if(model.get(*box)->part.angularVelocity.y<2) return 19;
    if(!model.setProperty(*box,"AssemblyAngularVelocity",V{0,0,0})||!model.setProperty(*box,"Orientation",V{0,30,0})||!bridge.step()) return 20;
    if(std::abs(model.get(*box)->part.orientation.y-30)>0.1) return 21;
    if(!model.setProperty(*box,"CanCollide",true)||!bridge.step()) return 22;
    if(std::abs(model.get(*box)->part.orientation.y-30)>0.1) return 23;
    {
        rcc::DataModel other(16);
        auto ws=other.getService("Workspace");
        auto ground=other.create(rcc::DataModel::Kind::part,"Ground",*ws);
        auto falling=other.create(rcc::DataModel::Kind::part,"Falling",*ws);
        if(!ground || !falling) return 31;
        if(!other.setProperty(*ground,"Anchored",true)||!other.setProperty(*ground,"Size",V{40,2,40})||!other.setProperty(*ground,"Position",V{0,-1,0})||!other.setProperty(*falling,"Position",V{0,5,0})) return 32;
        rcc::WorldPhysics grouped(lib,other);
        if(!grouped.registerCollisionGroup("Ghost")||grouped.registerCollisionGroup("Ghost")||!grouped.configureCollision("Default","Ghost",false)||!grouped.assignCollisionGroup(*falling,"Ghost")) return 33;
        if(std::get<std::string>(*other.getProperty(*falling,"CollisionGroup"))!="Ghost") return 47;
        if(other.setProperty(*falling,"CollisionGroup",std::string("Unknown"))) return 48;
        if(!other.getService("PhysicsService")) return 49;
        for(int i=0;i<30;++i) if(!grouped.step()) return 34;
        if(other.get(*falling)->part.position.y>-2) return 35;
        rcc::WorldPhysics::RayOptions ghost;
        ghost.collisionGroup="Ghost";
        if(grouped.raycast(V{10,10,0},V{0,-20,0},ghost)) return 43;
        if(!grouped.raycast(V{10,10,0},V{0,-20,0})) return 44;
        ghost.collisionGroup="Unknown";
        if(grouped.raycast(V{10,10,0},V{0,-20,0},ghost)) return 45;
        if(!other.configureCollision("Default","Ghost",true)) return 36;
        if(!other.setProperty(*falling,"Position",V{0,5,0})||!other.setProperty(*falling,"AssemblyLinearVelocity",V{0,0,0})) return 37;
        for(int i=0;i<180;++i) if(!grouped.step()) return 38;
        if(std::abs(other.get(*falling)->part.position.y-0.5)>0.15) return 39;
        ghost.collisionGroup="Ghost";
        if(!grouped.raycast(V{10,10,0},V{0,-20,0},ghost)) return 46;
    }
    {
        rcc::JobManager jobs(1);
        auto job=jobs.create();
        rcc::EngineClock clock(jobs);
        if(!job || !jobs.start(*job) || !clock.attach(*job)) return 50;
        auto& scene=*jobs.world(*job);
        auto ws=scene.getService("Workspace");
        auto part=scene.create(rcc::DataModel::Kind::part,"Test",*ws);
        if(!part || !scene.setProperty(*ws,"Gravity",0.0)) return 51;
        rcc::WorldPhysics simulation(lib,scene);
        auto simulate=[&](auto id,auto& world) {
            return id==*job && &world==&scene && simulation.step();
        };
        auto scripted=jobs.execute(*job,"workspace:FindFirstChild('Test'):ApplyImpulse(Vector3.new(8000,0,0)) return 1");
        if(!scripted || scripted->status ||
           !simulation.applyForce(*part,V{0,240000,0}) ||
           !simulation.applyForce(*part,V{0,240000,0}) ||
           simulation.applyForce(*part,V{0,1e10,0})) return 52;
        auto half=clock.advance(clock.step/2,simulate);
        if(!half || half->steps || scene.get(*part)->part.velocity!=V{}) return 53;
        auto full=clock.advance(clock.step/2,simulate);
        if(!full || full->delivered!=1 || full->simulationFailed) return 54;
        auto speed=scene.get(*part)->part.velocity;
        if(std::abs(speed.x-1)>0.01 || std::abs(speed.y-1)>0.01) return 55;
        auto next=clock.advance(clock.step,simulate);
        speed=scene.get(*part)->part.velocity;
        if(!next || next->delivered!=1 || std::abs(speed.x-1)>0.01 || std::abs(speed.y-1)>0.01) return 56;
        auto failure=clock.advance(clock.step,[](auto,auto&){return false;});
        if(!failure || failure->simulationFailed!=1 || failure->delivered || clock.detach(*job)) return 57;
    }
    {
        rcc::DataModel scene(12);
        auto ws=*scene.getService("Workspace");
        auto a=*scene.create(rcc::DataModel::Kind::part,"Anchor",ws);
        auto b=*scene.create(rcc::DataModel::Kind::part,"Payload",ws);
        scene.setProperty(a,"Anchored",true);
        scene.setProperty(b,"Position",V{0,5,0});
        rcc::WorldPhysics simulation(lib,scene);
        if(!simulation.weld(a,b) || simulation.weld(b,a) || simulation.weld(a,a)) return 58;
        for(int i=0;i<30;++i) if(!simulation.step()) return 59;
        if(std::abs(scene.get(b)->part.position.y-5)>0.05) return 60;
        if(!simulation.unweld(b,a) || simulation.unweld(a,b)) return 61;
        for(int i=0;i<6;++i) if(!simulation.step()) return 62;
        if(scene.get(b)->part.position.y>4.5) return 63;
        if(!simulation.weld(a,b) || !simulation.step() || !scene.destroy(a) || !simulation.step()) return 64;
    }
    {
        rcc::DataModel scene(16);
        auto ws=*scene.getService("Workspace");
        auto part=*scene.create(rcc::DataModel::Kind::part,"Material",ws);
        if(!scene.setProperty(ws,"Gravity",0.0) ||
           !scene.setProperty(part,"Size",V{1,1,1})) return 65;
        using M=rcc::DataModel::PhysicalMaterial;
        if(!scene.setPhysicalMaterial(part,M{2000,.4,.1})) return 66;
        if(std::abs(rcc::DataModel::mass(scene.get(part)->part)-2000)>0.01) return 67;
        if(scene.setPhysicalMaterial(part,M{-1,.4,.1}) ||
           scene.setPhysicalMaterial(part,M{2000,3,.1}) ||
           scene.setPhysicalMaterial(part,M{2000,.4,2})) return 68;
        if(std::abs(rcc::DataModel::mass(scene.get(part)->part)-2000)>0.01) return 69;
        rcc::WorldPhysics simulation(lib,scene);
        if(!simulation.step()) return 70;
        if(!scene.setPhysicalMaterial(part,M{500,.2,0}) ||
           !simulation.step()) return 71;
        if(std::abs(rcc::DataModel::mass(scene.get(part)->part)-500)>0.01) return 72;
        // A fixed force over one step must produce inverse-density velocity changes.
        if(!scene.setProperty(part,"AssemblyLinearVelocity",V{}) ||
           !simulation.step()) return 75;
        if(!simulation.applyForce(part,V{30000,0,0}) ||
           !simulation.step()) return 76;
        if(std::abs(scene.get(part)->part.velocity.x-1)>0.05) return 77;
        if(!scene.setPhysicalMaterial(part,std::nullopt) ||
           !simulation.step()) return 73;
        if(std::abs(rcc::DataModel::mass(scene.get(part)->part)-1000)>0.01) return 74;
        // Reset must restore native mass as well as the DataModel value.
        if(!scene.setProperty(part,"AssemblyLinearVelocity",V{}) ||
           !simulation.step()) return 78;
        if(!simulation.applyForce(part,V{30000,0,0}) ||
           !simulation.step()) return 79;
        if(std::abs(scene.get(part)->part.velocity.x-0.5)>0.05) return 80;
        // Reject non-finite material inputs without changing the active default.
        const double nan=std::numeric_limits<double>::quiet_NaN();
        const double inf=std::numeric_limits<double>::infinity();
        if(scene.setPhysicalMaterial(part,M{nan,.2,0}) ||
           scene.setPhysicalMaterial(part,M{1000,inf,0}) ||
           scene.setPhysicalMaterial(part,M{1000,.2,nan}) ||
           scene.get(part)->part.material.has_value()) return 81;
        // A live density change must preserve the existing linear velocity.
        const auto before=scene.get(part)->part.velocity;
        if(!scene.setPhysicalMaterial(part,M{2000,.2,0}) ||
           !simulation.step()) return 82;
        if(std::abs(scene.get(part)->part.velocity.x-before.x)>0.05) return 83;
        // Resizing must update both reported mass and native acceleration.
        if(!scene.setProperty(part,"Size",V{2,1,1}) ||
           !scene.setProperty(part,"AssemblyLinearVelocity",V{}) ||
           !simulation.step()) return 84;
        if(std::abs(rcc::DataModel::mass(scene.get(part)->part)-4000)>0.01) return 85;
        if(!simulation.applyForce(part,V{240000,0,0}) ||
           !simulation.step()) return 86;
        if(std::abs(scene.get(part)->part.velocity.x-1)>0.05) return 87;
    }
    // Density-weighted assembly center and parallel-axis inertia.
    {
        struct Member { rcc::DataModel::PartProperties last; };
        std::map<int,Member> members;
        auto& a=members[1].last;
        auto& b=members[2].last;
        a.size=b.size=V{1,1,1};
        a.position=V{0,0,0};
        b.position=V{3,0,0};
        a.material=rcc::DataModel::PhysicalMaterial{100,.2,0};
        b.material=rcc::DataModel::PhysicalMaterial{200,.2,0};
        auto assembly=rcc::componentInertia(members,std::vector<int>{1,2});
        if(std::abs(assembly.mass-300)>0.01 || std::abs(assembly.center.x-2)>0.01) return 88;
        if(std::abs(assembly.inertia.xx-50)>0.01 ||
           std::abs(assembly.inertia.yy-650)>0.01 ||
           std::abs(assembly.inertia.zz-650)>0.01) return 89;
        auto spin=assembly.inertia.solve(V{0,0,650});
        if(std::abs(spin.z-1)>0.001) return 90;
    }
    {
        rcc::DataModel scene(16);
        auto ws=*scene.getService("Workspace");
        auto id=*scene.create(rcc::DataModel::Kind::part,"Sphere",ws);
        using S=rcc::DataModel::Shape;
        if(scene.setShape(id,S::sphere) || !scene.setProperty(id,"Size",V{2,2,2}) ||
           !scene.setShape(id,S::sphere) || scene.setProperty(id,"Size",V{2,3,2}) ||
           !scene.setProperty(ws,"Gravity",0.0)) return 91;
        const double mass=4188.79020478639;
        auto p=scene.get(id)->part;
        if(std::abs(rcc::DataModel::mass(p)-mass)>0.01) return 92;
        rcc::Tensor tensor;
        tensor.addPart(p);
        if(std::abs(tensor.xx-mass*.4)>0.01) return 93;
        rcc::WorldPhysics simulation(lib,scene);
        if(!simulation.step() || simulation.raycast(V{.9,.9,-3},V{0,0,6})) return 94;
        if(!simulation.applyForce(id,V{mass*60,0,0}) || !simulation.step() ||
           std::abs(scene.get(id)->part.velocity.x-1)>0.05) return 95;
        if(!scene.setShape(id,S::box) || !simulation.step()) return 96;
        if(std::abs(rcc::DataModel::mass(scene.get(id)->part)-8000)>0.01) return 97;
    }
    {
        rcc::DataModel scene(16);
        auto ws=*scene.getService("Workspace");
        auto id=*scene.create(rcc::DataModel::Kind::part,"Cylinder",ws);
        using S=rcc::DataModel::Shape;
        if(!scene.setProperty(id,"Size",V{2,4,2}) || !scene.setShape(id,S::cylinder) ||
           scene.setProperty(id,"Size",V{2,4,3}) || !scene.setProperty(ws,"Gravity",0.0)) return 98;
        const double mass=12566.3706143592;
        auto p=scene.get(id)->part;
        if(std::abs(rcc::DataModel::mass(p)-mass)>0.01) return 99;
        rcc::Tensor tensor;
        tensor.addPart(p);
        if(std::abs(tensor.yy-mass*.5)>0.01 ||
           std::abs(tensor.xx-mass*(.25+16.0/12))>0.01) return 100;
        rcc::WorldPhysics simulation(lib,scene);
        if(!simulation.step() || simulation.raycast(V{.9,3,.9},V{0,-6,0})) return 101;
        if(!simulation.raycast(V{0,3,0},V{0,-6,0})) return 102;
        if(!simulation.applyForce(id,V{mass*60,0,0}) || !simulation.step() ||
           std::abs(scene.get(id)->part.velocity.x-1)>0.05) return 103;
    }
    {
        rcc::DataModel scene(16);
        auto ws=*scene.getService("Workspace");
        auto id=*scene.create(rcc::DataModel::Kind::part,"Capsule",ws);
        using S=rcc::DataModel::Shape;
        constexpr double diameter=4.0, minimumHeight=4.1;
        const double below=std::nextafter(minimumHeight,diameter);
        if(!scene.setProperty(id,"Size",V{diameter,below,diameter}) ||
           scene.setShape(id,S::capsule) ||
           !scene.setProperty(id,"Size",V{diameter,minimumHeight,diameter}) ||
           !scene.setShape(id,S::capsule) ||
           scene.setProperty(id,"Size",V{diameter,below,diameter})) return 110;
        if(!scene.setProperty(ws,"Gravity",0.0)) return 111;
        {
            rcc::WorldPhysics boundarySimulation(lib,scene);
            if(!boundarySimulation.step()) return 112;
            const auto hit=boundarySimulation.raycast(V{0,3,0},V{0,-6,0});
            if(!hit || hit->instance!=id ||
               std::abs(hit->position.y-minimumHeight/2)>0.01) return 113;
        }
        if(!scene.setProperty(id,"Size",V{2,4,2}) || !scene.setShape(id,S::capsule) ||
           scene.setProperty(id,"Size",V{2,2,2}) || !scene.setProperty(ws,"Gravity",0.0)) return 104;
        const double mass=10471.975511966;
        auto p=scene.get(id)->part;
        if(std::abs(rcc::DataModel::mass(p)-mass)>0.01) return 105;
        rcc::Tensor tensor;
        tensor.addPart(p);
        if(std::abs(tensor.yy-mass*.46)>0.01 ||
           std::abs(tensor.xx-mass*(.6*(.25+1.0/3)+.4*2.15))>0.01) return 106;
        rcc::WorldPhysics simulation(lib,scene);
        if(!simulation.step() || simulation.raycast(V{.9,1.9,-3},V{0,0,6})) return 107;
        if(!simulation.raycast(V{0,3,0},V{0,-6,0})) return 108;
        if(!simulation.applyForce(id,V{mass*60,0,0}) || !simulation.step() ||
           std::abs(scene.get(id)->part.velocity.x-1)>0.05) return 109;
    }
    return 0;
}
