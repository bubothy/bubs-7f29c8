#pragma once
#include "datamodel.h"
#include "physics_world.h"
#include <map>
#include <string>
#include <string_view>
namespace rcc {
class WorldPhysics {
    struct Entry { JPH::BodyID body; DataModel::PartProperties last; };
    DataModel& model_;
    PhysicsWorld physics_;
    std::map<DataModel::Id,Entry> entries_;
public:
    WorldPhysics(PhysicsLibrary& lib,DataModel& model):model_(model),physics_(lib){}
    bool registerCollisionGroup(std::string_view name) {
        return model_.registerCollisionGroup(name);
    }
    bool configureCollision(std::string_view a,std::string_view b,bool enabled) {
        auto x=model_.collisionGroupId(a),y=model_.collisionGroupId(b);
        if(!x || !y) return false;
        // Rebuild synchronized bodies at the next step to discard cached contacts.
        for(const auto& [id,e]:entries_) physics_.remove(e.body);
        entries_.clear();
        return physics_.configureCollision(*x,*y,enabled);
    }
    bool assignCollisionGroup(DataModel::Id id,std::string_view name) {
        return model_.setProperty(id,"CollisionGroup",std::string(name));
    }
    struct RayOptions {
        std::vector<DataModel::Id> roots;
        bool include=false;
        bool respectCanCollide=false;
        std::string collisionGroup="Default";
    };
    struct RayHit { DataModel::Id instance; DataModel::Vector3 position; double distance; DataModel::Vector3 normal; };
    std::optional<RayHit> raycast(DataModel::Vector3 origin,DataModel::Vector3 direction) const { return raycast(origin,direction,RayOptions{}); }
    std::optional<RayHit> raycast(DataModel::Vector3 origin,DataModel::Vector3 direction,const RayOptions& options) const {
        if(options.roots.size()>256) return {};
        auto group=model_.collisionGroupId(options.collisionGroup);
        if(!group) return {};
        struct Filter final : JPH::BodyFilter {
            const WorldPhysics& world;
            const RayOptions& options;
            unsigned group;
            explicit Filter(const WorldPhysics& w,const RayOptions& o,unsigned g):world(w),options(o),group(g){}
            bool ShouldCollide(const JPH::BodyID& body) const override {
                for(const auto& [id,e]:world.entries_) if(e.body==body) {
                    auto n=world.model_.get(id);
                    if(!n || !(options.respectCanCollide?n->part.canCollide:(n->part.canCollide || n->part.canQuery))) return false;
                    if(!world.physics_.collisionAllowed(group,world.model_.collisionGroupId(n->part.collisionGroup).value_or(0))) return false;
                    bool matched=false;
                    for(auto root:options.roots) if(id==root || world.model_.isDescendantOf(id,root)) { matched=true; break; }
                    return options.include?matched:!matched;
                }
                return false;
            }
        } filter(*this,options,*group);
        auto hit=physics_.raycast(JPH::RVec3(origin.x,origin.y,origin.z),JPH::Vec3(direction.x,direction.y,direction.z),filter);
        if(!hit) return {};
        for(const auto& [id,e]:entries_) if(e.body==hit->body && model_.get(id)) {
            double t=hit->fraction;
            return RayHit{id,{origin.x+direction.x*t,origin.y+direction.y*t,origin.z+direction.z*t},
                std::sqrt(direction.x*direction.x+direction.y*direction.y+direction.z*direction.z)*t,{hit->normal.GetX(),hit->normal.GetY(),hit->normal.GetZ()}};
        }
        return {};
    }
    bool step() {
        auto workspace=model_.getService("Workspace");
        if(!workspace) return false;
        if(!physics_.gravity(std::get<double>(*model_.getProperty(*workspace,"Gravity")))) return false;
        for(auto it=entries_.begin();it!=entries_.end();) {
            auto n=model_.get(it->first);
            if(!n || !model_.isDescendantOf(it->first,*workspace) || n->part.collisionGroup!=it->second.last.collisionGroup || n->part.canCollide!=it->second.last.canCollide ||
               n->part.orientation!=it->second.last.orientation || n->part.position!=it->second.last.position || n->part.size!=it->second.last.size ||
               n->part.anchored!=it->second.last.anchored) {
                physics_.remove(it->second.body); it=entries_.erase(it);
            } else ++it;
        }
        for(auto id:model_.descendants(*workspace)) {
            auto n=model_.get(id);
            if(n->kind!=DataModel::Kind::part || entries_.contains(id)) continue;
            const auto& p=n->part;
            auto body=physics_.box(JPH::RVec3(p.position.x,p.position.y,p.position.z),
                JPH::Vec3(static_cast<float>(p.size.x/2),static_cast<float>(p.size.y/2),static_cast<float>(p.size.z/2)),p.anchored,p.canCollide,JPH::Quat::sEulerAngles(JPH::Vec3(p.orientation.x*0.0174532925199433,p.orientation.y*0.0174532925199433,p.orientation.z*0.0174532925199433)),model_.collisionGroupId(p.collisionGroup).value_or(0));
            if(!body) return false;
            if(!p.anchored && !physics_.velocity(*body,JPH::Vec3(p.velocity.x,p.velocity.y,p.velocity.z))) { physics_.remove(*body); return false; }
            if(!p.anchored && !physics_.angularVelocity(*body,JPH::Vec3(p.angularVelocity.x,p.angularVelocity.y,p.angularVelocity.z))) { physics_.remove(*body); return false; }
            entries_.emplace(id,Entry{*body,p});
        }
        for(auto& [id,e]:entries_) {
            auto n=model_.get(id);
            if(!e.last.anchored && n->part.angularVelocity!=e.last.angularVelocity) {
                auto v=n->part.angularVelocity;
                if(!physics_.angularVelocity(e.body,JPH::Vec3(v.x,v.y,v.z))) return false;
            }
            if(!e.last.anchored && n->part.velocity!=e.last.velocity) {
                auto v=n->part.velocity;
                if(!physics_.velocity(e.body,JPH::Vec3(v.x,v.y,v.z))) return false;
            }
        }
        if(!physics_.step()) return false;
        for(auto& [id,e]:entries_) {
            if(e.last.anchored) continue;
            auto p=physics_.position(e.body);
            if(!p) return false;
            DataModel::Vector3 v{p->GetX(),p->GetY(),p->GetZ()};
            if(!model_.setProperty(id,"Position",v)) return false;
            e.last.position=v;
            auto vel=physics_.velocity(e.body);
            if(!vel) return false;
            DataModel::Vector3 speed{vel->GetX(),vel->GetY(),vel->GetZ()};
            if(!model_.setProperty(id,"AssemblyLinearVelocity",speed)) return false;
            e.last.velocity=speed;
            auto angular=physics_.angularVelocity(e.body);
            if(!angular) return false;
            DataModel::Vector3 spin{angular->GetX(),angular->GetY(),angular->GetZ()};
            if(!model_.setProperty(id,"AssemblyAngularVelocity",spin)) return false;
            e.last.angularVelocity=spin;
            auto q=physics_.rotation(e.body);
            if(!q) return false;
            auto angles=q->GetEulerAngles();
            DataModel::Vector3 degrees{angles.GetX()*57.2957795130823,angles.GetY()*57.2957795130823,angles.GetZ()*57.2957795130823};
            if(!model_.setProperty(id,"Orientation",degrees)) return false;
            e.last.orientation=model_.get(id)->part.orientation;
        }
        return true;
    }
};
}
