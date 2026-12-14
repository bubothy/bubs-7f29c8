#pragma once
#include "datamodel.h"
#include "physics_world.h"
#include <map>
namespace rcc {
class WorldPhysics {
    struct Entry { JPH::BodyID body; DataModel::PartProperties last; };
    DataModel& model_;
    PhysicsWorld physics_;
    std::map<DataModel::Id,Entry> entries_;
public:
    WorldPhysics(PhysicsLibrary& lib,DataModel& model):model_(model),physics_(lib){}
    bool step() {
        auto workspace=model_.getService("Workspace");
        if(!workspace) return false;
        if(!physics_.gravity(std::get<double>(*model_.getProperty(*workspace,"Gravity")))) return false;
        for(auto it=entries_.begin();it!=entries_.end();) {
            auto n=model_.get(it->first);
            if(!n || !model_.isDescendantOf(it->first,*workspace) || n->part.canCollide!=it->second.last.canCollide ||
               n->part.position!=it->second.last.position || n->part.size!=it->second.last.size ||
               n->part.anchored!=it->second.last.anchored) {
                physics_.remove(it->second.body); it=entries_.erase(it);
            } else ++it;
        }
        for(auto id:model_.descendants(*workspace)) {
            auto n=model_.get(id);
            if(n->kind!=DataModel::Kind::part || entries_.contains(id)) continue;
            const auto& p=n->part;
            auto body=physics_.box(JPH::RVec3(p.position.x,p.position.y,p.position.z),
                JPH::Vec3(static_cast<float>(p.size.x/2),static_cast<float>(p.size.y/2),static_cast<float>(p.size.z/2)),p.anchored,p.canCollide);
            if(!body) return false;
            entries_.emplace(id,Entry{*body,p});
        }
        if(!physics_.step()) return false;
        for(auto& [id,e]:entries_) {
            if(e.last.anchored) continue;
            auto p=physics_.position(e.body);
            if(!p) return false;
            DataModel::Vector3 v{p->GetX(),p->GetY(),p->GetZ()};
            if(!model_.setProperty(id,"Position",v)) return false;
            e.last.position=v;
        }
        return true;
    }
};
}
