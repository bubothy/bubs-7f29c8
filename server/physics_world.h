#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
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
    friend class MechanismSolver;
    friend class ContactTracker;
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
    struct Weld { JPH::BodyID a,b; JPH::Ref<JPH::TwoBodyConstraint> joint; };
    std::vector<Weld> welds_;
    void releaseWelds(JPH::BodyID id) {
        std::erase_if(welds_,[&](const Weld& w) {
            if(w.a!=id && w.b!=id) return false;
            system_.GetBodyInterface().ActivateConstraint(w.joint);
            system_.RemoveConstraint(w.joint);
            return true;
        });
    }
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
        for(auto id:bodies_) { releaseWelds(id); bi.RemoveBody(id); bi.DestroyBody(id); }
    }
    struct Material { float density=1000.0f; float friction=0.2f; float restitution=0.0f; };
    std::optional<JPH::BodyID> box(JPH::RVec3 position,JPH::Vec3 half,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0, std::optional<Material> material={}) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000 || !std::isfinite(half[i]) || half[i]<0.05f || half[i]>10000) return {};
        if(material && (!std::isfinite(material->density) || material->density<0.01f || material->density>100000.0f ||
            !std::isfinite(material->friction) || material->friction<0 || material->friction>2 ||
            !std::isfinite(material->restitution) || material->restitution<0 || material->restitution>1)) return {};
        JPH::BoxShapeSettings shape(half,0.02f);
        if(material) shape.mDensity=material->density;
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(anchored?0:1)));
        // Sensors participate in pair filtering but never resolve contacts.
        settings.mIsSensor=!collide;
        if(material) { settings.mFriction=material->friction; settings.mRestitution=material->restitution; }
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    std::optional<JPH::BodyID> sphere(JPH::RVec3 position,float radius,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0, std::optional<Material> material={}) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000) return {};
        if(!std::isfinite(radius) || radius<0.05f || radius>10000) return {};
        if(material && (!std::isfinite(material->density) || material->density<0.01f || material->density>100000.0f ||
            !std::isfinite(material->friction) || material->friction<0 || material->friction>2 ||
            !std::isfinite(material->restitution) || material->restitution<0 || material->restitution>1)) return {};
        JPH::SphereShapeSettings shape(radius);
        if(material) shape.mDensity=material->density;
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(anchored?0:1)));
        // Sensors participate in pair filtering but never resolve contacts.
        settings.mIsSensor=!collide;
        if(material) { settings.mFriction=material->friction; settings.mRestitution=material->restitution; }
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    std::optional<JPH::BodyID> cylinder(JPH::RVec3 position,float halfHeight,float radius,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0, std::optional<Material> material={}) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000) return {};
        if(!std::isfinite(halfHeight) || halfHeight<0.05f || halfHeight>10000) return {};
        if(!std::isfinite(radius) || radius<0.05f || radius>10000) return {};
        if(material && (!std::isfinite(material->density) || material->density<0.01f || material->density>100000.0f ||
            !std::isfinite(material->friction) || material->friction<0 || material->friction>2 ||
            !std::isfinite(material->restitution) || material->restitution<0 || material->restitution>1)) return {};
        JPH::CylinderShapeSettings shape(halfHeight,radius,0.02f);
        if(material) shape.mDensity=material->density;
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(anchored?0:1)));
        // Sensors participate in pair filtering but never resolve contacts.
        settings.mIsSensor=!collide;
        if(material) { settings.mFriction=material->friction; settings.mRestitution=material->restitution; }
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    std::optional<JPH::BodyID> capsule(JPH::RVec3 position,float halfHeight,float radius,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0, std::optional<Material> material={}) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000) return {};
        if(!std::isfinite(halfHeight) || halfHeight<0.05f || halfHeight>10000) return {};
        if(!std::isfinite(radius) || radius<0.05f || radius>10000) return {};
        if(material && (!std::isfinite(material->density) || material->density<0.01f || material->density>100000.0f ||
            !std::isfinite(material->friction) || material->friction<0 || material->friction>2 ||
            !std::isfinite(material->restitution) || material->restitution<0 || material->restitution>1)) return {};
        JPH::CapsuleShapeSettings shape(halfHeight,radius);
        if(material) shape.mDensity=material->density;
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(anchored?0:1)));
        // Sensors participate in pair filtering but never resolve contacts.
        settings.mIsSensor=!collide;
        if(material) { settings.mFriction=material->friction; settings.mRestitution=material->restitution; }
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    std::optional<JPH::BodyID> convex(JPH::RVec3 position,const JPH::Array<JPH::Vec3>& points,bool anchored,bool collide=true,JPH::Quat rotation=JPH::Quat::sIdentity(),unsigned group=0, std::optional<Material> material={}) {
        if(group>=32 || bodies_.size()>=256) return {};
        for(int i=0;i<3;++i)
            if(!std::isfinite(position[i]) || std::abs(position[i])>100000) return {};
        if(points.size()<4 || points.size()>64) return {};
        for(const auto& point:points) for(int i=0;i<3;++i)
            if(!std::isfinite(point[i]) || std::abs(point[i])>10000) return {};
        if(material && (!std::isfinite(material->density) || material->density<0.01f || material->density>100000.0f ||
            !std::isfinite(material->friction) || material->friction<0 || material->friction>2 ||
            !std::isfinite(material->restitution) || material->restitution<0 || material->restitution>1)) return {};
        JPH::ConvexHullShapeSettings shape(points,0.0f);
        if(material) shape.mDensity=material->density;
        auto result=shape.Create();
        if(result.HasError()) return {};
        JPH::BodyCreationSettings settings(result.Get(),position,rotation,anchored?JPH::EMotionType::Static:JPH::EMotionType::Dynamic,static_cast<JPH::ObjectLayer>(group*3+(anchored?0:1)));
        // Sensors participate in pair filtering but never resolve contacts.
        settings.mIsSensor=!collide;
        if(material) { settings.mFriction=material->friction; settings.mRestitution=material->restitution; }
        auto id=system_.GetBodyInterface().CreateAndAddBody(settings,anchored?JPH::EActivation::DontActivate:JPH::EActivation::Activate);
        if(id.IsInvalid()) return {};
        bodies_.push_back(id);
        return id;
    }
    // Subgroups are dense body slots, independent of the named layer matrix.
    void setPairExclusions(const std::vector<std::pair<JPH::BodyID,JPH::BodyID>>& pairs) {
        if(pairs.empty()) return;
        JPH::Ref<JPH::GroupFilterTable> table=new JPH::GroupFilterTable(256);
        for(auto [a,b]:pairs) table->DisableCollision(a.GetIndex(),b.GetIndex());
        for(auto id:bodies_)
            system_.GetBodyInterface().SetCollisionGroup(id,JPH::CollisionGroup(table,0,id.GetIndex()));
    }
    bool collisionAllowed(unsigned a,unsigned b) const { return a<32 && b<32 && pair_.allowed[a][b]; }
    bool configureCollision(unsigned a,unsigned b,bool enabled) {
        if(a>=32 || b>=32 || !bodies_.empty()) return false;
        pair_.allowed[a][b]=pair_.allowed[b][a]=enabled; return true;
    }
    // Lock the current relative transform. Body removal also removes its joints.
    bool weld(JPH::BodyID a,JPH::BodyID b) {
        auto owns=[&](auto id){ return std::find(bodies_.begin(),bodies_.end(),id)!=bodies_.end(); };
        if(a==b || !owns(a) || !owns(b)) return false;
        for(const auto& w:welds_)
            if((a==w.a && b==w.b) || (a==w.b && b==w.a)) return true;
        if(welds_.size()>=256) return false;
        auto& bi=system_.GetBodyInterface();
        if(bi.GetMotionType(a)==JPH::EMotionType::Static && bi.GetMotionType(b)==JPH::EMotionType::Static)
            return false;
        JPH::FixedConstraintSettings settings;
        settings.mAutoDetectPoint=true;
        auto joint=bi.CreateConstraint(&settings,a,b);
        if(!joint) return false;
        welds_.push_back({a,b,joint});
        system_.AddConstraint(joint);
        bi.ActivateConstraint(joint);
        return true;
    }
    bool unweld(JPH::BodyID a,JPH::BodyID b) {
        for(auto it=welds_.begin();it!=welds_.end();++it) {
            if((a==it->a && b==it->b) || (a==it->b && b==it->a)) {
                system_.GetBodyInterface().ActivateConstraint(it->joint);
                system_.RemoveConstraint(it->joint);
                welds_.erase(it);
                return true;
            }
        }
        return false;
    }
    bool remove(JPH::BodyID id) {
        auto it=std::find(bodies_.begin(),bodies_.end(),id);
        if(it==bodies_.end()) return false;
        releaseWelds(id);
        auto& bi=system_.GetBodyInterface(); bi.RemoveBody(id); bi.DestroyBody(id); bodies_.erase(it); return true;
    }
    bool gravity(double g) {
        if(!std::isfinite(g)||std::abs(g)>10000) return false;
        auto next=JPH::Vec3(0,static_cast<float>(-g),0);
        if(system_.GetGravity()!=next) {
            system_.SetGravity(next);
            auto& bi=system_.GetBodyInterface();
            for(auto body:bodies_) if(bi.GetMotionType(body)==JPH::EMotionType::Dynamic)
                bi.ActivateBody(body);
        }
        return true;
    }
    bool applyLoads(JPH::BodyID id,JPH::Vec3 impulse,JPH::Vec3 force,JPH::Vec3 angular=JPH::Vec3::sZero()) {
        if(std::find(bodies_.begin(),bodies_.end(),id)==bodies_.end()) return false;
        for(int i=0;i<3;++i)
            if(!std::isfinite(impulse[i]) || !std::isfinite(force[i]) || !std::isfinite(angular[i])) return false;
        auto& bi=system_.GetBodyInterface();
        if(bi.GetMotionType(id)!=JPH::EMotionType::Dynamic) return false;
        if(!impulse.IsNearZero(0.0f)) bi.AddImpulse(id,impulse);
        if(!angular.IsNearZero(0.0f)) bi.AddAngularImpulse(id,angular);
        if(!force.IsNearZero(0.0f)) bi.AddForce(id,force);
        return true;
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
