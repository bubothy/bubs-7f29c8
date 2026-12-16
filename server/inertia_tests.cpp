#include "world_physics.h"

int main() {
    using namespace rcc;
    auto close=[](V3 a,V3 b,double tolerance=1e-8) {
        return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<tolerance;
    };
    struct Entry {DataModel::PartProperties last;};
    std::map<DataModel::Id,Entry> entries;
    auto& rod=entries[1].last;
    rod.size={2,1,1};
    rod.orientation={0,0,45};
    rod.position={-1,0,0};
    Tensor box;
    box.addBox(rod);
    if(!close(box.apply({1,0,0}),{1750./3,-250,0})) return 1;
    auto& cube=entries[2].last;
    cube.size={1,1,1};
    cube.position={2,3,3};
    DataModel::Topology graph;
    graph.welded.emplace(1,2);
    auto a=assemblyInertia(graph,entries,2);
    if(a.mass!=3000 || a.anchored || !close(a.center,{0,1,1})) return 2;
    if(!close(a.inertia.apply({1,0,0}),{12750,-6250,-6000})) return 3;
    // Verify the inverse on each basis direction, including coupled axes.
    for(V3 axis : {V3{1,0,0},V3{0,1,0},V3{0,0,1}}) {
        if(!close(a.inertia.solve(a.inertia.apply(axis)),axis)) return 12;
    }
    // Empty and rank-deficient tensors must not produce angular increments.
    Tensor empty;
    if(!close(empty.solve({1,2,3}),{})) return 13;
    Tensor singular;
    singular.addMoment({0,0,1},1);
    if(!close(singular.solve({1,2,3}),{})) return 14;
    // Unequal masses and a general spin exercise all off-diagonal terms.
    V3 angular{1000,-2500,4300},linear{1,2,3};
    auto spin=a.inertia.solve(angular);
    V3 sum{},moment{};
    auto add=[](V3& a,V3 b){a.x+=b.x; a.y+=b.y; a.z+=b.z;};
    for(const auto& [id,e]:entries) {
        auto [p,l]=a.distribute(e.last,linear,spin);
        auto r=a.offset(e.last.position);
        add(sum,p);
        add(moment,l);
        add(moment,{r.y*p.z-r.z*p.y,r.z*p.x-r.x*p.z,r.x*p.y-r.y*p.x});
    }
    if(!close(sum,{3000,6000,9000}) || !close(moment,angular)) return 4;
    cube.anchored=true;
    if(!assemblyInertia(graph,entries,1).anchored) return 5;

    PhysicsLibrary lib;
    DataModel model(16);
    auto ws=model.getService("Workspace");
    if(!ws || !model.setProperty(*ws,"Gravity",0.0)) return 6;
    auto left=model.create(DataModel::Kind::part,"Left",*ws);
    auto right=model.create(DataModel::Kind::part,"Right",*ws);
    if(!left || !right) return 7;
    for(auto id:{*left,*right}) {
        if(!model.setProperty(id,"Size",V3{1,1,1}) ||
           !model.setProperty(id,"Position",V3{id==*left?-2.:2.,0,0})) return 8;
    }
    WorldPhysics world(lib,model);
    // Two unit cubes: Iz = 2 * 1000 * (4 + 1/6). Total angular impulse
    // 5000 gives 0.6 rad/s, with a simultaneous 1 stud/s translation.
    if(!world.weld(*left,*right) ||
       !model.applyImpulse(*left,{2000,0,0},{0,0,3000}) ||
       !model.applyImpulse(*right,{},{0,0,2000}) || !world.step()) return 9;
    for(auto id:{*left,*right}) {
        auto p=model.get(id)->part;
        if(!close(p.angularVelocity,{0,0,.6},.01) ||
           !close(p.velocity,{1,id==*left?-1.2:1.2,0},.025)) return 10;
    }
    if(!world.step() || !close(model.get(*left)->part.angularVelocity,{0,0,.6},.02)) return 11;
    return 0;
}
