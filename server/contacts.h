#pragma once
#include "datamodel.h"
#include "physics_world.h"
#include <map>
#include <set>

namespace rcc {
// Read Jolt's completed contact cache on the host thread. A sleeping pair
// can disappear from that cache without separating. Retain it only while
// both physical bodies are unchanged and inactive.
class ContactTracker {
    using Id=DataModel::Id;
    PhysicsWorld& physics_;
    DataModel& model_;
    std::map<Id,JPH::BodyID> previous_;
    DataModel::Edges resting_;
public:
    ContactTracker(PhysicsWorld& physics,DataModel& model):physics_(physics),model_(model) {}
    void prepare(const auto& entries) {
        auto& system=physics_.system_;
        auto& bi=system.GetBodyInterface();
        auto same=[&](Id id) {
            auto found=entries.find(id);
            return found!=entries.end() && previous_.contains(id) && found->second.body==previous_.at(id);
        };
        // Removing a support must wake a sleeping payload, including when
        // CanTouch was disabled and no script received its contact.
        for(auto [a,b]:resting_) {
            if(same(a) && same(b)) continue;
            for(auto id:{a,b}) if(same(id) && !entries.at(id).last.anchored)
                bi.ActivateBody(entries.at(id).body);
        }
        for(auto& [id,e]:entries) {
            auto& p=model_.physicsState(id);
            if(!p.anchored) {
                {
                    JPH::BodyLockWrite lock(system.GetBodyLockInterface(),e.body);
                    if(lock.Succeeded() && lock.GetBody().GetAllowSleeping()!=p.allowSleep)
                        lock.GetBody().SetAllowSleeping(p.allowSleep);
                }
                if(p.wake || (!p.allowSleep && !bi.IsActive(e.body))) bi.ActivateBody(e.body);
            }
            p.wake=false;
        }
    }
    void synchronize(const auto& entries) {
        auto& system=physics_.system_;
        auto& bi=system.GetBodyInterface();
        DataModel::Edges physical,touches;
        std::map<Id,JPH::BodyID> current;
        std::set<Id> inactive;
        for(auto& [id,e]:entries) {
            current.emplace(id,e.body);
            auto& p=model_.physicsState(id);
            bool active=bi.IsActive(e.body);
            p.sleeping=!active && !p.anchored;
            if(!active && previous_.contains(id) && previous_.at(id)==e.body) inactive.insert(id);
        }
        for(auto a=current.begin();a!=current.end();++a) {
            for(auto b=std::next(a);b!=current.end();++b) {
                auto pair=std::make_pair(a->first,b->first);
                if(!system.WereBodiesInContact(a->second,b->second) &&
                   !(inactive.contains(a->first) && inactive.contains(b->first) && resting_.contains(pair))) continue;
                physical.insert(pair);
                if(model_.physicsState(a->first).canTouch && model_.physicsState(b->first).canTouch)
                    touches.insert(pair);
            }
        }
        previous_=std::move(current);
        resting_=std::move(physical);
        model_.recordTouches(std::move(touches));
    }
};
}
