#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <array>
#include <cmath>
#include <algorithm>
#include <optional>
#include <vector>
namespace rcc {
class PhysicsLibrary {
public:
    PhysicsLibrary() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();
    }
    ~PhysicsLibrary() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance=nullptr;
    }
    PhysicsLibrary(const PhysicsLibrary&)=delete;
    PhysicsLibrary& operator=(const PhysicsLibrary&)=delete;
};
class PhysicsWorld {
    struct Broad final : JPH::BroadPhaseLayerInterface {
        JPH::uint GetNumBroadPhaseLayers() const override { return 3; }
        JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer l) const override { return JPH::BroadPhaseLayer(static_cast<JPH::uint8>(l%3)); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer l) const override { return l==JPH::BroadPhaseLayer(0)?"Static":"Dynamic"; }
#endif
    } broad_;
    struct Pair final : JPH::ObjectLayerPairFilter {
        std::array<std::array<bool,32>,32> allowed{};
        Pair(){ for(auto& row:allowed) row.fill(true); }
        bool ShouldCollide(JPH::ObjectLayer a,JPH::ObjectLayer b) const override { return a/3<32 && b/3<32 && allowed[a/3][b/3] && a%3!=2 && b%3!=2 && (a%3==1 || b%3==1); }
    } pair_;
    struct Against final : JPH::ObjectVsBroadPhaseLayerFilter {
        bool ShouldCollide(JPH::ObjectLayer a,JPH::BroadPhaseLayer b) const override { return a%3!=2 && b!=JPH::BroadPhaseLayer(2) && (a%3==1 || b==JPH::BroadPhaseLayer(1)); }
    } against_;
    JPH::TempAllocatorImpl temp_{10*1024*1024};
    JPH::JobSystemThreadPool jobs_{JPH::cMaxPhysicsJobs,JPH::cMaxPhysicsBarriers,0};
    JPH::PhysicsSystem system_;
    std::vector<JPH::BodyID> bodies_;
public:
    explicit PhysicsWorld(PhysicsLibrary&) {
        bodies_.reserve(256);
        system_.Init(256,0,4096,4096,broad_,against_,pair_);
        system_.SetGravity(JPH::Vec3(0,-196.2f,0));
    }
    PhysicsWorld(const PhysicsWorld&)=delete;
    PhysicsWorld& operator=(const PhysicsWorld&)=delete;
    ~PhysicsWorld() {
        auto& bi=system_.GetBodyInterface();
        for(auto id:bodies_) { bi.RemoveBody(id); bi.DestroyBody(id); }
    }
    std::optional<JPH::BodyID> box(JPH::RVec3 position,JPH::Vec3 half,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000 || !std::isfinite(half[i]) || half[i]<0.05f || half[i]>10000) return {};
        JPH::BoxShapeSettings shape(half,0.02f);
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(collide?(anchored?0:1):2)));
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    bool collisionAllowed(unsigned a,unsigned b) const { return a<32 && b<32 && pair_.allowed[a][b]; }
    bool configureCollision(unsigned a,unsigned b,bool enabled) {
        if(a>=32 || b>=32 || !bodies_.empty()) return false;
        pair_.allowed[a][b]=pair_.allowed[b][a]=enabled; return true;
    }
    bool remove(JPH::BodyID id) {
        auto it=std::find(bodies_.begin(),bodies_.end(),id);
        if(it==bodies_.end()) return false;
        auto& bi=system_.GetBodyInterface(); bi.RemoveBody(id); bi.DestroyBody(id); bodies_.erase(it); return true;
    }
    bool gravity(double g) {
        if(!std::isfinite(g)||std::abs(g)>10000) return false;
        system_.SetGravity(JPH::Vec3(0,static_cast<float>(-g),0)); return true;
    }
    bool velocity(JPH::BodyID id,JPH::Vec3 v) {
        for(auto own:bodies_) if(own==id) {
            auto& bi=system_.GetBodyInterface();
            if(bi.GetMotionType(id)!=JPH::EMotionType::Dynamic) return false;
            bi.SetLinearVelocity(id,v); return true;
        }
        return false;
    }
    std::optional<JPH::Vec3> velocity(JPH::BodyID id) {
        for(auto own:bodies_) if(own==id) return system_.GetBodyInterface().GetLinearVelocity(id);
        return {};
    }
    bool angularVelocity(JPH::BodyID id,JPH::Vec3 v) {
        for(auto own:bodies_) if(own==id) {
            auto& bi=system_.GetBodyInterface();
            if(bi.GetMotionType(id)!=JPH::EMotionType::Dynamic) return false;
            bi.SetAngularVelocity(id,v); return true;
        }
        return false;
    }
    std::optional<JPH::Vec3> angularVelocity(JPH::BodyID id) {
        for(auto own:bodies_) if(own==id) return system_.GetBodyInterface().GetAngularVelocity(id);
        return {};
    }
    std::optional<JPH::Quat> rotation(JPH::BodyID id) {
        for(auto own:bodies_) if(own==id) return system_.GetBodyInterface().GetRotation(id);
        return {};
    }
    struct RayHit { JPH::BodyID body; float fraction; JPH::Vec3 normal; };
    std::optional<RayHit> raycast(JPH::RVec3 origin,JPH::Vec3 direction,const JPH::BodyFilter& filter=JPH::BodyFilter{}) const {
        for(int i=0;i<3;++i)
            if(!std::isfinite(origin[i]) || std::abs(origin[i])>100000 || !std::isfinite(direction[i]) || std::abs(direction[i])>100000) return {};
        if(direction.LengthSq()<1e-12f) return {};
        JPH::RayCastResult hit;
        if(!system_.GetNarrowPhaseQuery().CastRay(JPH::RRayCast(origin,direction),hit,{}, {},filter)) return {};
        JPH::BodyLockRead lock(system_.GetBodyLockInterface(),hit.mBodyID);
        if(!lock.Succeeded()) return {};
        auto normal=lock.GetBody().GetWorldSpaceSurfaceNormal(hit.mSubShapeID2,origin+direction*hit.mFraction);
        return RayHit{hit.mBodyID,hit.mFraction,normal};
    }
    bool step() { return system_.Update(1.0f/60.0f,1,&temp_,&jobs_)==JPH::EPhysicsUpdateError::None; }
    std::optional<JPH::RVec3> position(JPH::BodyID id) {
        for(auto own:bodies_) if(own==id) return system_.GetBodyInterface().GetPosition(id);
        return {};
    }
};
}
