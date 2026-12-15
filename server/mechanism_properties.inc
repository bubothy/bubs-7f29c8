// Private DataModel helpers. Keep the public property names, storage and
// validation bounds in one table for both native and Luau callers.
struct ScalarField {
    std::string_view kind,key;
    double Mechanism::*field;
    double min,max;
};
static const ScalarField* scalarField(const Mechanism& m,std::string_view key) {
    static constexpr ScalarField fields[]={
        {"HingeConstraint","LowerAngle",&Mechanism::lower,-180,180},
        {"HingeConstraint","UpperAngle",&Mechanism::upper,-180,180},
        {"HingeConstraint","TargetAngle",&Mechanism::targetAngle,-180,180},
        {"HingeConstraint","AngularVelocity",&Mechanism::angularSpeed,-10000,10000},
        {"HingeConstraint","AngularSpeed",&Mechanism::maxSpeed,0,10000},
        {"HingeConstraint","MotorMaxTorque",&Mechanism::maxTorque,0,1e9},
        {"HingeConstraint","ServoMaxTorque",&Mechanism::servoTorque,0,1e9},
        {"SpringConstraint","FreeLength",&Mechanism::freeLength,0,1e5},
        {"SpringConstraint","MinLength",&Mechanism::lower,0,1e5},
        {"SpringConstraint","MaxLength",&Mechanism::upper,0,1e5},
        {"SpringConstraint","Stiffness",&Mechanism::stiffness,0,1e9},
        {"SpringConstraint","Damping",&Mechanism::damping,0,1e9},
        {"SpringConstraint","MaxForce",&Mechanism::maxForce,0,1e9},
        {"LinearVelocity","LineVelocity",&Mechanism::lineSpeed,-10000,10000},
        {"LinearVelocity","MaxForce",&Mechanism::maxForce,0,1e9},
        {"AngularVelocity","MaxTorque",&Mechanism::maxTorque,0,1e9},
        {"AlignPosition","MaxForce",&Mechanism::maxForce,0,1e9},
        {"AlignPosition","MaxVelocity",&Mechanism::maxSpeed,0,10000},
        {"AlignPosition","Responsiveness",&Mechanism::responsiveness,0,200},
        {"AlignOrientation","MaxTorque",&Mechanism::maxTorque,0,1e9},
        {"AlignOrientation","MaxAngularVelocity",&Mechanism::maxSpeed,0,10000},
        {"AlignOrientation","Responsiveness",&Mechanism::responsiveness,0,200}
    };
    for(auto& f:fields) if(f.kind==m.kind && f.key==key) return &f;
    return nullptr;
}
static bool bounded(V3 v,double limit) {
    return std::abs(v.x)<=limit && std::abs(v.y)<=limit && std::abs(v.z)<=limit;
}
static double inner(V3 a,V3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static V3 perpendicular(V3 a,V3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static bool normalize(V3& a) {
    double length=std::hypot(a.x,a.y,a.z);
    if(!std::isfinite(length) || length<1e-10) return false;
    a={a.x/length,a.y/length,a.z/length};
    return true;
}
static bool validFrame(const Frame& f) {
    return bounded(f.p,1e5) && std::abs(inner(f.x,f.x)-1)<1e-6 &&
           std::abs(inner(f.y,f.y)-1)<1e-6 && std::abs(inner(f.z,f.z)-1)<1e-6 &&
           std::abs(inner(f.x,f.y))<1e-6 && std::abs(inner(f.x,f.z))<1e-6 &&
           std::abs(inner(f.y,f.z))<1e-6 && inner(perpendicular(f.x,f.y),f.z)>0;
}
std::optional<Property> attachmentProperty(const Instance& n,std::string_view key) const {
    bool world=key.starts_with("World");
    if(world) key.remove_prefix(5);
    auto f=world?worldFrame(n):n.local;
    if(key=="CFrame") return f;
    if(key=="Position") return f.p;
    if(key=="Orientation") return f.degrees();
    if(key=="Axis") return f.x;
    if(key=="SecondaryAxis") return f.y;
    return {};
}
bool setAttachment(Instance& n,std::string_view key,const Property& value) {
    bool world=key.starts_with("World");
    if(world) key.remove_prefix(5);
    auto f=world?worldFrame(n):n.local;
    if(key=="CFrame") {
        auto v=std::get_if<Frame>(&value);
        if(!v || !validFrame(*v)) return false;
        f=*v;
    } else {
        auto v=std::get_if<V3>(&value);
        if(!v || !bounded(*v,1e6)) return false;
        if(key=="Position") f.p=*v;
        else if(key=="Orientation") {
            auto p=f.p;
            f=Frame::eulerDegrees(*v);
            f.p=p;
        } else if(key=="Axis" || key=="SecondaryAxis") {
            bool primary=key=="Axis";
            auto& axis=primary?f.x:f.y;
            axis=*v;
            if(!normalize(axis)) return false;
            f.z=perpendicular(f.x,f.y);
            if(!normalize(f.z)) {
                V3 fallback=std::abs(axis.z)<0.9?V3{0,0,1}:V3{0,1,0};
                f.z=perpendicular(axis,fallback);
                if(!normalize(f.z)) return false;
            }
            if(primary) f.y=perpendicular(f.z,f.x);
            else f.x=perpendicular(f.y,f.z);
        } else return false;
    }
    if(world) f=partFrame(n.parent.value_or(0)).inverse()*f;
    if(!validFrame(f)) return false;
    n.local=f;
    return true;
}
static bool vectorKey(const Mechanism& m,std::string_view key) {
    return (m.kind=="VectorForce" && key=="Force") ||
           (m.kind=="LinearVelocity" && key=="VectorVelocity") ||
           (m.kind=="AngularVelocity" && key=="AngularVelocity");
}
static bool relativeMover(const Mechanism& m) {
    return m.kind=="VectorForce" || m.kind=="LinearVelocity" || m.kind=="AngularVelocity";
}
static bool forceController(const Mechanism& m) {
    return m.kind=="LinearVelocity" || m.kind=="AlignPosition";
}
static bool reactionKey(const Mechanism& m,std::string_view key) {
    return (m.kind=="AlignPosition" && key=="ReactionForceEnabled") ||
        ((m.kind=="AngularVelocity" || m.kind=="AlignOrientation") && key=="ReactionTorqueEnabled");
}
static bool centerKey(const Mechanism& m,std::string_view key) {
    return (m.kind=="VectorForce" || m.kind=="AlignPosition") && key=="ApplyAtCenterOfMass";
}
std::optional<Property> mechanismProperty(const Instance& n,std::string_view key) const {
    const auto& m=mechanisms_.at(n.id);
    if(key=="Active") return resolve(n.id,workspaceId()).has_value();
    if(auto f=scalarField(m,key)) return m.*(f->field);
    if(vectorKey(m,key)) return m.vector;
    if(relativeMover(m) && key=="RelativeTo") return std::string(m.relativeToSecond?"Attachment1":m.relative?"Attachment0":"World");
    if(centerKey(m,key)) return m.atCenter;
    if(reactionKey(m,key)) return m.reaction;
    if(m.align() && key=="RigidityEnabled") return m.rigid;
    if(forceController(m)) {
        if(key=="MaxAxesForce") return m.axes;
        if(key=="ForceLimitMode") return m.forceMode;
    }
    if(m.kind=="AlignPosition" && key=="ForceRelativeTo") return m.forceFrame;
    if(m.kind=="LinearVelocity") {
        if(key=="VelocityConstraintMode") return m.velocityMode;
        if(key=="ForceLimitsEnabled") return m.forceLimits;
        if(key=="LineDirection") return m.line;
        if(key=="PrimaryTangentAxis") return m.primary;
        if(key=="SecondaryTangentAxis") return m.secondary;
        if(key=="PlaneVelocity") return m.plane;
        if(key=="MaxPlanarAxesForce") return m.planeLimits;
    }
    if(m.kind=="AlignPosition" && key=="Position") return m.target.p;
    if(m.kind=="AlignOrientation" && key=="CFrame") return m.target;
    if((m.align() && key=="Mode") || (m.kind=="HingeConstraint" && key=="ActuatorType")) return m.mode;
    if((m.kind=="HingeConstraint" || m.kind=="SpringConstraint") && key=="LimitsEnabled") return m.limits;
    if((m.kind=="SpringConstraint" && key=="CurrentLength") ||
       (m.kind=="HingeConstraint" && key=="CurrentAngle")) {
        if(!nodes_.contains(n.part0) || !nodes_.contains(n.part1)) return 0.0;
        auto a=worldFrame(nodes_.at(n.part0)), b=worldFrame(nodes_.at(n.part1));
        if(key=="CurrentLength") return std::hypot(a.p.x-b.p.x,a.p.y-b.p.y,a.p.z-b.p.z);
        return std::atan2(inner(a.z,b.y),inner(a.y,b.y))*180/std::numbers::pi;
    }
    return {};
}
static bool setMechanism(Mechanism& m,std::string_view key,const Property& value) {
    if(auto f=scalarField(m,key)) {
        auto v=std::get_if<double>(&value);
        if(!v || !std::isfinite(*v) || *v<f->min || *v>f->max) return false;
        if((f->field==&Mechanism::lower && *v>m.upper) ||
           (f->field==&Mechanism::upper && *v<m.lower)) return false;
        m.*(f->field)=*v;
        return true;
    }
    if(auto v=std::get_if<bool>(&value)) {
        if(centerKey(m,key)) m.atCenter=*v;
        else if(reactionKey(m,key)) m.reaction=*v;
        else if(m.align() && key=="RigidityEnabled") m.rigid=*v;
        else if(m.kind=="LinearVelocity" && key=="ForceLimitsEnabled") m.forceLimits=*v;
        else if((m.kind=="HingeConstraint" || m.kind=="SpringConstraint") && key=="LimitsEnabled") m.limits=*v;
        else return false;
        return true;
    }
    if(auto s=std::get_if<std::string>(&value)) {
        if(relativeMover(m) && key=="RelativeTo") {
            if(*s!="World" && *s!="Attachment0" && *s!="Attachment1") return false;
            m.relative=*s=="Attachment0";
            m.relativeToSecond=*s=="Attachment1";
        }
        else if(forceController(m) && key=="ForceLimitMode" && (*s=="Magnitude" || *s=="PerAxis")) m.forceMode=*s;
        else if(m.kind=="AlignPosition" && key=="ForceRelativeTo" &&
                (*s=="World" || *s=="Attachment0" || *s=="Attachment1")) m.forceFrame=*s;
        else if(m.kind=="LinearVelocity" && key=="VelocityConstraintMode" &&
                (*s=="Vector" || *s=="Plane" || *s=="Line")) m.velocityMode=*s;
        else if(m.align() && key=="Mode" && (*s=="OneAttachment" || *s=="TwoAttachment")) m.mode=*s;
        else if(m.kind=="HingeConstraint" && key=="ActuatorType" &&
                (*s=="None" || *s=="Motor" || *s=="Servo")) m.mode=*s;
        else return false;
        return true;
    }
    if(auto v=std::get_if<V2>(&value); v && m.kind=="LinearVelocity") {
        if(key=="PlaneVelocity" && std::abs(v->x)<=10000 && std::abs(v->y)<=10000) m.plane=*v;
        else if(key=="MaxPlanarAxesForce" && v->x>=0 && v->x<=1e9 && v->y>=0 && v->y<=1e9) m.planeLimits=*v;
        else return false;
        return true;
    }
    if(auto v=std::get_if<V3>(&value)) {
        if(vectorKey(m,key) && bounded(*v,m.kind=="VectorForce"?1e9:10000)) m.vector=*v;
        else if(forceController(m) && key=="MaxAxesForce" && bounded(*v,1e9) &&
                v->x>=0 && v->y>=0 && v->z>=0) m.axes=*v;
        else if(m.kind=="LinearVelocity" && (key=="LineDirection" || key=="PrimaryTangentAxis" || key=="SecondaryTangentAxis")) {
            auto axis=*v;
            if(!normalize(axis)) return false;
            if(key=="LineDirection") m.line=axis;
            else if(key=="PrimaryTangentAxis") m.primary=axis;
            else m.secondary=axis;
        }
        else if(m.kind=="AlignPosition" && key=="Position" && bounded(*v,1e5)) m.target.p=*v;
        else return false;
        return true;
    }
    if(auto f=std::get_if<Frame>(&value); f && m.kind=="AlignOrientation" && key=="CFrame" && validFrame(*f)) {
        m.target=*f;
        return true;
    }
    return false;
}
