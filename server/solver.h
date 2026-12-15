#pragma once
#include "physics_world.h"
#include "datamodel.h"
#include "mechanisms.h"
#include "inertia.h"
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
    // Inverse effective mass at a world-space application point along an axis.
    static double compliance(const AssemblyInertia& body,Vec at,Vec axis) {
        if(body.anchored) return 0;
        auto r=(at-vec(body.center)).Cross(axis);
        return 1/body.mass+r.Dot(vec(body.inertia.solve(value(r))));
    }
    void spring(const Mechanism& m,Id a,Id b,const AssemblyInertia& first,const AssemblyInertia& second) {
        auto p=point(a,m.local0),q=point(b,m.local1);
        float length=(q-p).Length();
        if(length<1e-6f) return;
        auto axis=(q-p)/length;
        double inverseMass=compliance(first,p,axis)+compliance(second,q,axis);
        float rate=axis.Dot(bi_.GetPointVelocity(b,q)-bi_.GetPointVelocity(a,p));
        // Backward Euler in the axial direction, retaining equal/opposite
        // attachment forces and their moment arms.
        constexpr double dt=1.0/60;
        double drag=m.damping+dt*m.stiffness;
        double f=(m.stiffness*(length-m.freeLength)+drag*rate)/(1+dt*drag*inverseMass);
        Vec load=axis*float(std::clamp(f,-m.maxForce,m.maxForce));
        if(load.IsNearZero()) return;
        if(!fixed(a)) bi_.AddForce(a,load,p);
        if(!fixed(b)) bi_.AddForce(b,-load,q);
    }
    static V3 value(Vec v) { return {v.GetX(),v.GetY(),v.GetZ()}; }
    static JPH::Quat quat(const Frame& f) {
        return JPH::Quat::sEulerAngles(vec(f.degrees())*rad);
    }
    static float clampAxis(float v,double limit) { return std::clamp(v,-float(limit),float(limit)); }
    static Vec controllerForce(const Mechanism& m,JPH::Quat frame,Vec velocity,float gain) {
        // Project in the actuator frame before clamping. Uncontrolled velocity
        // components are deliberately absent from the resulting load.
        bool axes=m.forceLimits && m.forceMode=="PerAxis" && !m.rigid;
        Vec load;
        if(m.velocityMode=="Line") {
            auto axis=frame*vec(m.line);
            load=axis*((float(m.lineSpeed)-axis.Dot(velocity))*gain);
        } else if(m.velocityMode=="Plane") {
            auto x=frame*vec(m.primary),y=frame*vec(m.secondary);
            y-=x*x.Dot(y);
            if(y.LengthSq()<1e-10f) return Vec::sZero();
            y=y.Normalized();
            float u=(float(m.plane.x)-x.Dot(velocity))*gain;
            float v=(float(m.plane.y)-y.Dot(velocity))*gain;
            if(axes) return x*clampAxis(u,m.planeLimits.x)+y*clampAxis(v,m.planeLimits.y);
            load=x*u+y*v;
        } else {
            load=(frame*vec(m.vector)-velocity)*gain;
            if(axes) return axesLimit(frame,load,m.axes);
        }
        return bounded(load,m.forceLimits?m.maxForce:1e12);
    }
    static Vec axesLimit(JPH::Quat frame,Vec force,V3 limits) {
        auto v=frame.Conjugated()*force;
        return frame*Vec(clampAxis(v.GetX(),limits.x),clampAxis(v.GetY(),limits.y),clampAxis(v.GetZ(),limits.z));
    }
    void move(const Mechanism& m,Id a,Id b,const auto& entries,const DataModel::Topology& graph) {
        auto members=graph.connected(m.a);
        auto body=componentInertia(entries,members);
        if(body.anchored) return;
        auto orientation=bi_.GetRotation(a)*quat(m.local0);
        auto second=m.b?bi_.GetRotation(b)*quat(m.local1):JPH::Quat::sIdentity();
        auto frame=m.relative?orientation:m.relativeToSecond?second:JPH::Quat::sIdentity();
        auto p=point(a,m.local0);
        auto center=vec(body.center);
        bool reaction=m.b && m.reaction;
        if(reaction && std::find(members.begin(),members.end(),m.b)!=members.end()) return;
        auto other=reaction?assemblyInertia(graph,entries,m.b):AssemblyInertia{};
        reaction=reaction && !other.anchored;
        auto push=[&](Id id,Vec load,Vec at) {
            if(!load.IsNearZero()) bi_.AddForce(id,load,at);
        };
        if(m.kind=="VectorForce") {
            push(a,frame*vec(m.vector),m.atCenter?center:p);
            return;
        }
        if(m.kind=="LinearVelocity") {
            auto velocity=bi_.GetPointVelocity(a,center);
            push(a,controllerForce(m,frame,velocity,float(60*body.mass)),center);
            return;
        }
        // Rigid tracking bypasses user caps but still respects finite host limits.
        float response=m.rigid?60.0f:float(std::min(m.responsiveness,30.0));
        double speed=m.rigid?10000:m.maxSpeed;
        if(m.kind=="AlignPosition") {
            auto q=m.b?point(b,m.local1):vec(m.target.p);
            auto delta=bounded((q-p)*response,speed)-bi_.GetPointVelocity(a,p);
            if(m.b) delta+=bi_.GetPointVelocity(b,q);
            if(delta.IsNearZero()) return;
            auto axis=delta.Normalized();
            auto at=m.atCenter?center:p;
            auto opposite=m.atCenter?vec(other.center):q;
            double inv=compliance(body,at,axis)+(reaction?compliance(other,opposite,axis):0);
            auto load=delta*float(60/inv);
            if(m.rigid || m.forceMode=="Magnitude") load=bounded(load,m.rigid?1e12:m.maxForce);
            else {
                auto basis=m.forceFrame=="Attachment0"?orientation:
                    m.forceFrame=="Attachment1"?second:JPH::Quat::sIdentity();
                load=axesLimit(basis,load,m.axes);
            }
            push(a,load,at);
            if(reaction) push(b,-load,opposite);
            return;
        }
        if(m.kind!="AngularVelocity" && m.kind!="AlignOrientation") return;
        auto goal=frame*vec(m.vector);
        if(m.kind=="AlignOrientation") {
            auto delta=(m.b?second:quat(m.target))*orientation.Conjugated();
            Vec axis;
            float angle;
            delta.GetAxisAngle(axis,angle);
            goal=bounded(axis*(angle*response),speed);
        }
        if(m.b) goal+=bi_.GetAngularVelocity(b);
        auto error=goal-bi_.GetAngularVelocity(a);
        if(error.IsNearZero()) return;
        auto acceleration=value(error*60.0f);
        auto torque=vec(body.inertia.apply(acceleration));
        if(reaction) {
            // Equal/opposite torques accelerate both bodies. Solve in relative
            // coordinates, including cross-axis coupling of rotated boxes.
            auto column=[&](V3 axis) {
                auto x=body.inertia.solve(axis),y=other.inertia.solve(axis);
                return V3{x.x+y.x,x.y+y.y,x.z+y.z};
            };
            auto x=column({1,0,0}),y=column({0,1,0}),z=column({0,0,1});
            Tensor compliance{x.x,y.y,z.z,x.y,x.z,y.z};
            torque=vec(compliance.solve(acceleration));
        }
        torque=bounded(torque,m.rigid?1e12:m.maxTorque);
        if(torque.IsNearZero()) return;
        bi_.AddTorque(a,torque);
        if(reaction) bi_.AddTorque(b,-torque);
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
    bool update(const std::vector<Mechanism>& specs,const auto& entries,const DataModel::Topology& graph) {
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
                    spring(m,a,b,assemblyInertia(graph,entries,m.a),assemblyInertia(graph,entries,m.b));
                }
            } else if(!fixed(a)) move(m,a,b,entries,graph);
        }
        return true;
    }
};
}
