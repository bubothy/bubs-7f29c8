#pragma once
#include "frame.h"
#include <cstdint>
#include <string>
#include <string_view>

namespace rcc {
// Attachment IDs live on the instance. The fixed step consumes a resolved
// snapshot, so the solver never retains a pointer into the instance registry.
struct Mechanism {
    std::uint64_t id=0,a=0,b=0;
    std::string kind;
    Frame local0{},local1{},target{};
    V3 vector{},line{1,0,0},primary{1,0,0},secondary{0,1,0};
    V3 axes{10000,10000,10000};
    V2 plane{},planeLimits{10000,10000};
    double lineSpeed=0;
    bool forceLimits=true,reaction=false,rigid=false;
    std::string velocityMode="Vector",forceMode="Magnitude",forceFrame="World";
    double stiffness=1000,damping=100,freeLength=1,lower=0,upper=1000;
    double maxForce=10000,maxTorque=10000,maxSpeed=100,responsiveness=10;
    double angularSpeed=0,targetAngle=0,servoTorque=10000;
    bool limits=false,relative=false,relativeToSecond=false,atCenter=false;
    std::string mode="None";
    bool operator==(const Mechanism&) const=default;
    bool align() const { return kind=="AlignPosition" || kind=="AlignOrientation"; }
    bool needsSecond() const {
        return relativeToSecond || kind=="HingeConstraint" || kind=="SpringConstraint" || (align() && mode=="TwoAttachment");
    }
    static bool supported(std::string_view s) {
        return s=="HingeConstraint" || s=="SpringConstraint" || s=="LinearVelocity" ||
               s=="AngularVelocity" || s=="VectorForce" || s=="AlignPosition" || s=="AlignOrientation";
    }
    explicit Mechanism(std::string_view type=""):kind(type) {
        if(kind=="HingeConstraint") { lower=-45; upper=45; maxSpeed=2; }
        if(align()) mode="TwoAttachment";
        if(kind=="VectorForce") relative=true;
    }
};
}
