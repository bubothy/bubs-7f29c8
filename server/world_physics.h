#pragma once
#include "datamodel.h"
#include "physics_world.h"
#include "solver.h"
#include "contacts.h"
#include "inertia.h"
#include <map>
#include <set>
#include <string>
#include <string_view>
namespace rcc {
class WorldPhysics {
    struct Entry { JPH::BodyID body; DataModel::PartProperties last; };
    DataModel& model_;
    PhysicsWorld physics_;
    MechanismSolver solver_{physics_};
    ContactTracker contacts_{physics_,model_};
    std::optional<unsigned> revision_;
    std::map<DataModel::Id,DataModel::Vector3> forces_;
    std::map<DataModel::Id,Entry> entries_;
    DataModel::Edges welds_;
    DataModel::Topology graph_;
    bool refreshPairs_=true;
    // A spanning forest holds each rigid component without redundant solver rows.
    bool synchronizeJoints() {
        using Id=DataModel::Id;
        std::map<Id,Id> parent;
        for(auto& [id,e]:entries_) parent[id]=id;
        auto root=[&](Id id) {
            while(parent.at(id)!=id) id=parent.at(id);
            return id;
        };
        for(auto [a,b]:graph_.welded) {
            auto x=root(a),y=root(b);
            if(x==y) continue;
            parent[y]=x;
            auto& first=entries_.at(a);
            auto& second=entries_.at(b);
            if(first.last.anchored && second.last.anchored) continue;
            if(!physics_.weld(first.body,second.body)) return false;
        }
        std::vector<std::pair<JPH::BodyID,JPH::BodyID>> pairs;
        if(!graph_.welded.empty() || !graph_.excluded.empty()) {
            for(auto& [id,r]:parent) r=root(id);
            for(auto& [a,x]:entries_) for(auto& [b,y]:entries_)
                if(a<b && (parent[a]==parent[b] || graph_.excluded.contains({a,b})))
                    pairs.emplace_back(x.body,y.body);
        }
        physics_.setPairExclusions(pairs);
        return true;
    }
public:
    WorldPhysics(PhysicsLibrary& lib,DataModel& model):model_(model),physics_(lib){}
    bool weld(DataModel::Id a,DataModel::Id b) {
        if(a>b) std::swap(a,b);
        auto x=model_.get(a),y=model_.get(b);
        if(a==b || !x || !y || x->kind!=DataModel::Kind::part || y->kind!=DataModel::Kind::part ||
           welds_.size()>=256) return false;
        return welds_.emplace(a,b).second;
    }
    bool unweld(DataModel::Id a,DataModel::Id b) {
        if(a>b) std::swap(a,b);
        if(!welds_.erase({a,b})) return false;
        return true;
    }
    bool registerCollisionGroup(std::string_view name) {
        return model_.registerCollisionGroup(name);
    }
    bool configureCollision(std::string_view a,std::string_view b,bool enabled) {
        return model_.configureCollision(a,b,enabled);
    }
    // Accumulate center-of-mass forces for the next fixed step only.
    bool applyForce(DataModel::Id id,DataModel::Vector3 force) {
        auto n=model_.get(id);
        if(!n || n->kind!=DataModel::Kind::part || n->part.anchored) return false;
        auto ws=model_.getService("Workspace");
        if(!ws || !model_.isDescendantOf(id,*ws)) return false;
        auto it=forces_.find(id);
        if(it!=forces_.end()) {
            force.x+=it->second.x;
            force.y+=it->second.y;
            force.z+=it->second.z;
        } else if(forces_.size()>=256) return false;
        for(double v:{force.x,force.y,force.z})
            if(!std::isfinite(v) || std::abs(v)>1e9) return false;
        forces_[id]=force;
        return true;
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
                    if(!world.model_.collisionAllowed(group,world.model_.collisionGroupId(n->part.collisionGroup).value_or(0))) return false;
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
        auto next=model_.topology();
        std::erase_if(welds_,[&](auto pair){return !model_.get(pair.first) || !model_.get(pair.second);});
        for(auto [a,b]:welds_)
            if(model_.isDescendantOf(a,*workspace) && model_.isDescendantOf(b,*workspace))
                next.welded.emplace(a,b);
        if(graph_!=next || revision_!=model_.collisionRevision()) {
            graph_=std::move(next);
            refreshPairs_=true;
            // Recreate bodies to invalidate cached contacts before changing layers.
            solver_.clear();
            for(const auto& [id,e]:entries_) physics_.remove(e.body);
            entries_.clear();
            for(unsigned a=0;a<32;++a)
                for(unsigned b=a;b<32;++b)
                    if(!physics_.configureCollision(a,b,model_.collisionAllowed(a,b))) return false;
            revision_=model_.collisionRevision();
        }
        for(auto it=entries_.begin();it!=entries_.end();) {
            auto n=model_.get(it->first);
            if(!n || !model_.isDescendantOf(it->first,*workspace) || n->part.collisionGroup!=it->second.last.collisionGroup || n->part.canCollide!=it->second.last.canCollide ||
               n->part.orientation!=it->second.last.orientation || n->part.position!=it->second.last.position || n->part.size!=it->second.last.size ||
               n->part.shape!=it->second.last.shape || n->part.material!=it->second.last.material || n->part.anchored!=it->second.last.anchored) {
                refreshPairs_=true;
                solver_.disconnect(it->second.body);
                physics_.remove(it->second.body); it=entries_.erase(it);
            } else ++it;
        }
        for(auto id:model_.descendants(*workspace)) {
            auto n=model_.get(id);
            if(n->kind!=DataModel::Kind::part || entries_.contains(id)) continue;
            const auto& p=n->part;
            std::optional<PhysicsWorld::Material> material;
            if(p.material) material=PhysicsWorld::Material{static_cast<float>(p.material->density),static_cast<float>(p.material->friction),static_cast<float>(p.material->restitution)};
            const JPH::RVec3 position(p.position.x,p.position.y,p.position.z);
            const auto rotation=JPH::Quat::sEulerAngles(JPH::Vec3(p.orientation.x*0.0174532925199433,p.orientation.y*0.0174532925199433,p.orientation.z*0.0174532925199433));
            const auto group=model_.collisionGroupId(p.collisionGroup).value_or(0);
            auto body=p.shape==DataModel::Shape::sphere
                ?physics_.sphere(position,static_cast<float>(p.size.x/2),p.anchored,p.canCollide,rotation,group,material)
                :p.shape==DataModel::Shape::cylinder
                ?physics_.cylinder(position,static_cast<float>(p.size.y/2),static_cast<float>(p.size.x/2),p.anchored,p.canCollide,rotation,group,material)
                :p.shape==DataModel::Shape::capsule
                ?physics_.capsule(position,static_cast<float>((p.size.y-p.size.x)/2),static_cast<float>(p.size.x/2),p.anchored,p.canCollide,rotation,group,material)
                :physics_.box(position,JPH::Vec3(static_cast<float>(p.size.x/2),static_cast<float>(p.size.y/2),static_cast<float>(p.size.z/2)),p.anchored,p.canCollide,rotation,group,material);
            if(!body) return false;
            if(!p.anchored && !physics_.velocity(*body,JPH::Vec3(p.velocity.x,p.velocity.y,p.velocity.z))) { physics_.remove(*body); return false; }
            if(!p.anchored && !physics_.angularVelocity(*body,JPH::Vec3(p.angularVelocity.x,p.angularVelocity.y,p.angularVelocity.z))) { physics_.remove(*body); return false; }
            refreshPairs_=true;
            entries_.emplace(id,Entry{*body,p});
        }
        if(refreshPairs_) {
            if(!synchronizeJoints()) return false;
            refreshPairs_=false;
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
        // Consume each component once, combining simultaneous impulses before
        // solving for a single rigid change of center velocity and spin.
        using V=DataModel::Vector3;
        std::map<DataModel::Id,DataModel::Impulses> pending,loads;
        for(const auto& [id,e]:entries_) {
            auto load=model_.takeImpulses(id);
            if(load.linear!=V{} || load.angular!=V{}) pending.emplace(id,load);
        }
        while(!pending.empty()) {
            auto members=graph_.connected(pending.begin()->first);
            V impulse{},angular{};
            auto accumulate=[](V& a,V b){a.x+=b.x; a.y+=b.y; a.z+=b.z;};
            for(auto member:members) {
                auto it=pending.find(member);
                if(it==pending.end()) continue;
                accumulate(impulse,it->second.linear);
                accumulate(angular,it->second.angular);
                pending.erase(it);
            }
            auto a=componentInertia(entries_,members);
            if(a.anchored || !a.mass) continue;
            V linear{impulse.x/a.mass,impulse.y/a.mass,impulse.z/a.mass};
            V spin=a.inertia.solve(angular);
            for(auto member:members)
                loads[member]=a.distribute(entries_.at(member).last,linear,spin);
        }
        for(const auto& [id,e]:entries_) {
            if(e.last.anchored || (!loads.contains(id) && !forces_.contains(id))) continue;
            auto [i,t]=loads[id];
            auto f=forces_[id];
            if(!physics_.applyLoads(e.body,JPH::Vec3(i.x,i.y,i.z),JPH::Vec3(f.x,f.y,f.z),JPH::Vec3(t.x,t.y,t.z))) return false;
        }
        forces_.clear();
        if(!solver_.update(model_.mechanisms(),entries_,graph_)) return false;
        contacts_.prepare(entries_);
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
        contacts_.synchronize(entries_);
        return true;
    }
};
}
