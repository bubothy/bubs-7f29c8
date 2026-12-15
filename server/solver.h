#pragma once
#include "physics_world.h"
#include "datamodel.h"
#include "mechanisms.h"
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/DistanceConstraint.h>
#include <map>

namespace rcc {
// Host-owned, between the body's synchronization and Jolt's fixed update.
class MechanismSolver {
    using Vec=JPH::Vec3;
    using Id=JPH::BodyID;
    static constexpr float rad=std::numbers::pi_v<float>/180;
    static Vec vec(V3 v) { return Vec(v.x,v.y,v.z); }
    static Vec bounded(Vec v,double limit) {
        float length=v.Length();
        if(!std::isfinite(length)) return Vec::sZero();
        return length>limit ? v*float(limit/length) : v;
    }
    struct Joint {
        Mechanism spec;
        Id a,b;
        JPH::Ref<JPH::TwoBodyConstraint> handle;
        float offset;
    };
    std::map<std::uint64_t,Joint> joints_;
    JPH::PhysicsSystem& system_;
    JPH::BodyInterface& bi_;

    bool install(const Mechanism& m,Id a,Id b) {
        JPH::TwoBodyConstraint* joint=nullptr;
        float offset=0;
        if(m.kind=="HingeConstraint") {
            JPH::HingeConstraintSettings s;
            s.mSpace=JPH::EConstraintSpace::LocalToBodyCOM;
            s.mPoint1=vec(m.local0.p);
            s.mPoint2=vec(m.local1.p);
            s.mHingeAxis1=vec(m.local0.x);
            s.mHingeAxis2=vec(m.local1.x);
            s.mNormalAxis2=vec(m.local1.y);
            // Jolt requires an interval containing zero. Recenter the reference
            // so hinges with two positive (or negative) limits also work.
            if(m.limits) {
                offset=float((m.lower+m.upper)*0.5)*rad;
                float range=std::clamp(float((m.upper-m.lower)*0.5)*rad,1e-5f,std::numbers::pi_v<float>);
                s.mLimitsMin=-range;
                s.mLimitsMax=range;
            }
            s.mNormalAxis1=vec((m.local0*Frame::rx(offset)).y);
            s.mMotorSettings.SetTorqueLimit(float(m.maxTorque));
            joint=bi_.CreateConstraint(&s,a,b);
        } else {
            JPH::DistanceConstraintSettings s;
            s.mSpace=JPH::EConstraintSpace::LocalToBodyCOM;
            s.mPoint1=vec(m.local0.p);
            s.mPoint2=vec(m.local1.p);
            s.mMinDistance=float(m.lower);
            s.mMaxDistance=float(m.upper);
            joint=bi_.CreateConstraint(&s,a,b);
        }
        if(!joint) return false;
        joints_.emplace(m.id,Joint{m,a,b,joint,offset});
        system_.AddConstraint(joint);
        bi_.ActivateConstraint(joint);
        return true;
    }
    void drive(const Joint& j) {
        const auto& m=j.spec;
        if(m.mode=="None" || m.maxTorque<=0) return;
        auto& hinge=static_cast<JPH::HingeConstraint&>(*j.handle);
        float speed=float(m.angularSpeed);
        if(m.mode=="Servo") {
            double target=m.limits?std::clamp(m.targetAngle,m.lower,m.upper):m.targetAngle;
            double error=target*rad-j.offset-hinge.GetCurrentAngle();
            if(!m.limits) error=std::remainder(error,2*std::numbers::pi);
            speed=float(std::clamp(12*error,-m.maxSpeed,m.maxSpeed));
        }
        hinge.SetMotorState(JPH::EMotorState::Velocity);
        hinge.SetTargetAngularVelocity(speed);
    }
    bool fixed(Id id) const { return bi_.GetMotionType(id)==JPH::EMotionType::Static; }
    Vec point(Id id,const Frame& local) const {
        return bi_.GetPosition(id)+bi_.GetRotation(id)*vec(local.p);
    }
    void spring(const Mechanism& m,Id a,Id b,double inverseMass) {
        auto p=point(a,m.local0),q=point(b,m.local1);
        float length=(q-p).Length();
        if(length<1e-6f) return;
        auto axis=(q-p)/length;
        float rate=axis.Dot(bi_.GetPointVelocity(b,q)-bi_.GetPointVelocity(a,p));
        // Backward Euler in the axial direction, retaining equal/opposite
        // attachment forces and their moment arms.
        constexpr double dt=1.0/60;
        double drag=m.damping+dt*m.stiffness;
        double f=(m.stiffness*(length-m.freeLength)+drag*rate)/(1+dt*drag*inverseMass);
        Vec load=axis*float(std::clamp(f,-m.maxForce,m.maxForce));
        if(!fixed(a)) bi_.AddForce(a,load,p);
        if(!fixed(b)) bi_.AddForce(b,-load,q);
    }
    void move(const Mechanism& m,Id a,Id b,const DataModel::PartProperties& part) {
        auto rotation=bi_.GetRotation(a);
        auto vector=m.relative?rotation*vec(m.local0.rotate(m.vector)):vec(m.vector);
        if(m.relativeToSecond) vector=bi_.GetRotation(b)*vec(m.local1.rotate(m.vector));
        auto p=point(a,m.local0);
        if(m.kind=="VectorForce") {
            if(m.atCenter) bi_.AddForce(a,vector);
            else bi_.AddForce(a,vector,p);
            return;
        }
        float mass=float(DataModel::mass(part));
        float response=float(std::clamp(m.responsiveness,0.0,30.0));
        if(m.kind=="LinearVelocity" || m.kind=="AlignPosition") {
            auto goal=vector;
            if(m.kind=="AlignPosition") {
                auto target=m.b?point(b,m.local1):vec(m.target.p);
                goal=bounded((target-p)*response,m.maxSpeed);
            }
            auto load=bounded((goal-bi_.GetLinearVelocity(a))*(60*mass),m.maxForce);
            bi_.AddForce(a,load);
            return;
        }
        if(m.kind!="AngularVelocity" && m.kind!="AlignOrientation") return;
        auto goal=vector;
        if(m.kind=="AlignOrientation") {
            auto quat=[](const Frame& f){ return JPH::Quat::sEulerAngles(vec(f.degrees())*rad); };
            auto target=m.b?bi_.GetRotation(b)*quat(m.local1):quat(m.target);
            auto delta=target*(rotation*quat(m.local0)).Conjugated();
            Vec axis;
            float angle;
            delta.GetAxisAngle(axis,angle);
            goal=bounded(axis*(angle*response),m.maxSpeed);
        }
        // Map desired world acceleration through the box's local inertia tensor.
        auto accel=rotation.Conjugated()*((goal-bi_.GetAngularVelocity(a))*60.0f);
        auto d=part.size;
        Vec inertia(d.y*d.y+d.z*d.z,d.x*d.x+d.z*d.z,d.x*d.x+d.y*d.y);
        bi_.AddTorque(a,bounded(rotation*(accel*inertia*(mass/12)),m.maxTorque));
    }
public:
    explicit MechanismSolver(PhysicsWorld& world):system_(world.system_),bi_(system_.GetBodyInterface()) {}
    ~MechanismSolver() { clear(); }
    void clear() {
        for(auto& [id,j]:joints_) release(j);
        joints_.clear();
    }
    void disconnect(Id body) {
        std::erase_if(joints_,[&](const auto& item) {
            const auto& j=item.second;
            if(j.a!=body && j.b!=body) return false;
            release(j);
            return true;
        });
    }
private:
    void release(const Joint& j) {
        bi_.ActivateConstraint(j.handle);
        system_.RemoveConstraint(j.handle);
    }
public:
    bool update(const std::vector<Mechanism>& specs,const auto& entries) {
        std::erase_if(joints_,[&](const auto& item){
            auto it=std::lower_bound(specs.begin(),specs.end(),item.first,
                [](const auto& m,auto id){ return m.id<id; });
            if(it!=specs.end() && *it==item.second.spec) return false;
            release(item.second);
            return true;
        });
        for(const auto& m:specs) {
            if(!entries.contains(m.a) || (m.b && !entries.contains(m.b))) continue;
            auto a=entries.at(m.a).body;
            auto b=m.b?entries.at(m.b).body:Id{};
            if(m.kind=="SpringConstraint" || m.kind=="HingeConstraint") {
                if(!m.b || a==b || (fixed(a) && fixed(b))) continue;
                if(m.kind=="HingeConstraint" || m.limits) {
                    if(!joints_.contains(m.id) && !install(m,a,b)) return false;
                }
                if(m.kind=="HingeConstraint") drive(joints_.at(m.id));
                else {
                    auto inv=[&](auto id) {
                        const auto& p=entries.at(id).last;
                        return p.anchored?0.0:1/DataModel::mass(p);
                    };
                    spring(m,a,b,inv(m.a)+inv(m.b));
                }
            } else if(!fixed(a)) move(m,a,b,entries.at(m.a).last);
        }
        return true;
    }
};
}
