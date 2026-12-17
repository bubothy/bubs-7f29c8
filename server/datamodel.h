#pragma once
#include "mechanisms.h"
#include <cstdint>
#include <cstddef>
#include <map>
#include <set>
#include <algorithm>
#include <vector>
#include <optional>
#include <string>
#include <string_view>
#include <limits>
#include <variant>
#include <cmath>
namespace rcc {
class DataModel {
public:
    using Id=std::uint64_t;
    enum class Kind { root, folder, model, part, service, player, weld, noCollision, attachment, mechanism };
    using Vector3=V3;
    struct Color3 { double r,g,b; bool operator==(const Color3&) const = default; };
    using Property=std::variant<std::string,bool,double,Vector3,Color3,Frame,V2>;
    struct PhysicalMaterial {
        double density=1000, friction=.2, restitution=0;
        bool operator==(const PhysicalMaterial&) const = default;
    };
    enum class Shape { box, sphere, cylinder, capsule };
    struct PartProperties {
        Shape shape=Shape::box;
        std::optional<PhysicalMaterial> material;
        Vector3 pendingImpulse{}, pendingAngular{};
        Vector3 position{0,0,0}, size{4,1,2}, velocity{0,0,0}, angularVelocity{0,0,0}, orientation{0,0,0};
        std::string collisionGroup="Default";
        Color3 color{0.64,0.64,0.64};
        bool canTouch=true,allowSleep=true,sleeping=false,wake=false;
        int rootPriority=0;
        bool anchored=false, canCollide=true, canQuery=true;
        double transparency=0, reflectance=0;
    };
    struct Instance {
        Id id;
        Kind kind;
        std::string name;
        std::optional<Id> parent;
        PartProperties part{};
        std::uint64_t userId=0;
        Id part0=0, part1=0;
        bool enabled=true;
        Frame local{};
        bool constraint() const { return kind==Kind::weld || kind==Kind::noCollision; }
    };
    explicit DataModel(std::size_t capacity):capacity_(capacity ? capacity : 1) {
        nodes_.emplace(1,Instance{1,Kind::root,"DataModel",{}});
    }
    Id root() const { return 1; }
    std::size_t size() const { return nodes_.size(); }
    std::optional<Instance> get(Id id) const {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        return it->second;
    }
    std::optional<Id> create(Kind kind,std::string_view name,Id parent) {
        if(kind==Kind::mechanism && !Mechanism::supported(name)) return {};
        if ((kind!=Kind::attachment && kind!=Kind::mechanism && kind!=Kind::folder && kind!=Kind::model && kind!=Kind::part && kind!=Kind::weld && kind!=Kind::noCollision) ||
            name.empty() || name.size()>128 || name.find('\0')!=std::string_view::npos ||
            nodes_.size()>=capacity_ || !nodes_.contains(parent) ||
            next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_;
        nodes_.emplace(id,Instance{id,kind,std::string(name),parent});
        if(kind==Kind::mechanism) mechanisms_.try_emplace(id,name);
        ++next_;
        return id;
    }
    std::vector<Id> children(Id parent) const {
        std::vector<Id> out;
        if (!nodes_.contains(parent)) return out;
        for (const auto& [id,node]:nodes_) if (node.parent==parent) out.push_back(id);
        return out;
    }
    bool isDescendantOf(Id id, Id ancestor) const {
        auto it=nodes_.find(id);
        while (it!=nodes_.end() && it->second.parent) {
            auto parent=*it->second.parent;
            if (parent==ancestor) return true;
            it=nodes_.find(parent);
        }
        return false;
    }
    std::vector<Id> descendants(Id parent) const {
        std::vector<Id> out;
        for (const auto& [id,node]:nodes_) if (isDescendantOf(id,parent)) out.push_back(id);
        return out;
    }
    std::optional<Id> findFirstChild(Id parent, std::string_view name) const {
        if (!nodes_.contains(parent)) return {};
        for (const auto& [id,node]:nodes_) if (node.parent==parent && node.name==name) return id;
        return {};
    }
    bool setParent(Id id, Id parent) {
        auto it=nodes_.find(id);
        if (id==root() || id==parent || it==nodes_.end() || (it->second.kind==Kind::service || it->second.kind==Kind::player) || !nodes_.contains(parent) ||
            isDescendantOf(parent,id)) return false;
        it->second.parent=parent;
        return true;
    }
    const Mechanism* mechanism(Id id) const {
        auto it=mechanisms_.find(id);
        return it==mechanisms_.end()?nullptr:&it->second;
    }
    bool attach(Id id,bool second,Id attachment) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::mechanism) return false;
        auto& n=it->second;
        if(attachment && (!nodes_.contains(attachment) || nodes_.at(attachment).kind!=Kind::attachment ||
           attachment==(second?n.part0:n.part1))) return false;
        (second?n.part1:n.part0)=attachment;
        return true;
    }
    Frame partFrame(Id id) const {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return {};
        const auto& p=it->second.part;
        auto f=Frame::eulerDegrees(p.orientation);
        f.p=p.position;
        return f;
    }
    Frame worldFrame(const Instance& n) const {
        return partFrame(n.parent.value_or(0))*n.local;
    }
    std::optional<Mechanism> resolve(Id id,Id ws) const {
        auto settings=mechanism(id);
        if(!settings || !nodes_.at(id).enabled || !isDescendantOf(id,ws)) return {};
        auto& n=nodes_.at(id);
        auto m=*settings;
        m.id=id;
        auto bind=[&](Id attachment,Id& body,Frame& frame) {
            auto it=nodes_.find(attachment);
            if(it==nodes_.end() || !it->second.parent) return false;
            body=*it->second.parent;
            frame=it->second.local;
            return isDescendantOf(body,ws) && nodes_.at(body).kind==Kind::part;
        };
        if(!bind(n.part0,m.a,m.local0)) return {};
        if(m.needsSecond() && (!bind(n.part1,m.b,m.local1) || m.a==m.b)) return {};
        if(m.mode=="Servo") m.maxTorque=m.servoTorque;
        return m;
    }
    std::vector<Mechanism> mechanisms() const {
        std::vector<Mechanism> result;
        if(mechanisms_.empty()) return result;
        auto ws=workspaceId();
        for(auto& [id,settings]:mechanisms_) if(auto m=resolve(id,ws)) result.push_back(*m);
        return result;
    }
    bool endpoint(Id constraint,bool second,Id part) {
        auto it=nodes_.find(constraint);
        if(it==nodes_.end() || !it->second.constraint()) return false;
        auto& c=it->second;
        if(part && (!nodes_.contains(part) || nodes_.at(part).kind!=Kind::part ||
                    part==(second?c.part0:c.part1))) return false;
        (second?c.part1:c.part0)=part;
        return true;
    }
    using Edges=std::set<std::pair<Id,Id>>;
    // Coalesce host-only steps until the next VM frame. Normal EngineClock
    // operation emits once per successful fixed step.
    struct TouchEvent { Id receiver,other; bool ended; };
    std::vector<TouchEvent> takeTouchEvents() {
        std::vector<TouchEvent> result;
        auto diff=[&](const Edges& from,const Edges& to,bool ended) {
            for(auto [a,b]:from) if(!to.contains({a,b})) {
                if(touchObservers_.contains(a)) result.push_back({a,b,ended});
                if(touchObservers_.contains(b)) result.push_back({b,a,ended});
            }
        };
        diff(delivered_,touches_,true);
        diff(touches_,delivered_,false);
        delivered_=touches_;
        return result;
    }
    void observeTouches(Id id) { touchObservers_.insert(id); }
    std::set<Id> takeRetiredSignals() {
        std::set<Id> ids;
        ids.swap(retiredSignals_);
        return ids;
    }
    std::vector<Id> touching(Id id) const {
        std::vector<Id> result;
        for(auto [a,b]:touches_) {
            if(a==id && nodes_.contains(b)) result.push_back(b);
            if(b==id && nodes_.contains(a)) result.push_back(a);
        }
        return result;
    }
    bool wakePart(Id id) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return false;
        it->second.part.wake=true;
        return true;
    }
    struct Topology {
        Edges welded,excluded;
        bool operator==(const Topology&) const = default;
        std::vector<Id> connected(Id start,bool recursive=true) const {
            std::vector<Id> queue{start};
            std::set<Id> seen{start};
            for(std::size_t i=0;i<queue.size();++i) {
                for(auto [a,b]:welded) {
                    if(b==queue[i]) std::swap(a,b);
                    if(a==queue[i] && seen.insert(b).second) queue.push_back(b);
                }
                if(!recursive) break;
            }
            return queue;
        }
    };
    bool active(const Instance& c,Id ws) const {
        return c.constraint() && c.enabled && isDescendantOf(c.id,ws) &&
            isDescendantOf(c.part0,ws) && isDescendantOf(c.part1,ws);
    }
    Id workspaceId() const {
        for(auto& [id,n]:nodes_) if(n.kind==Kind::service && n.name=="Workspace") return id;
        return 0;
    }
    Topology topology() const {
        Topology graph;
        auto ws=workspaceId();
        for(auto& [id,c]:nodes_) if(active(c,ws)) {
            auto& edges=c.kind==Kind::weld?graph.welded:graph.excluded;
            edges.emplace(std::min(c.part0,c.part1),std::max(c.part0,c.part1));
        }
        return graph;
    }
    struct Assembly {
        Id root=0;
        double mass=0;
        Vector3 center{},velocity{},spin{};
        bool anchored=false;
    };
    bool setPhysicalMaterial(Id id,std::optional<PhysicalMaterial> m) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return false;
        if(m && (!std::isfinite(m->density) || m->density<.01 || m->density>100000 ||
                 !std::isfinite(m->friction) || m->friction<0 || m->friction>2 ||
                 !std::isfinite(m->restitution) || m->restitution<0 || m->restitution>1)) return false;
        it->second.part.material=m;
        return true;
    }
    // Initial native sphere contract: uniform dimensions only.
    static bool sphereSize(Vector3 v) {
        return std::isfinite(v.x) && v.x>=0.1 && v.x<=20000 && v.x==v.y && v.x==v.z;
    }
    // Native cylinder contract: circular cross-section, local Y axis.
    static bool cylinderSize(Vector3 v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && v.x>=0.1 && v.x<=20000 &&
            v.y>=0.1 && v.y<=20000 && v.x==v.z;
    }
    static bool capsuleSize(Vector3 v) {
        // Compare total height so rounding in subtraction does not reject the boundary.
        return cylinderSize(v) && v.y>=v.x+0.1;
    }
    bool setShape(Id id,Shape shape) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return false;
        if(shape!=Shape::box &&
           !(shape==Shape::sphere && sphereSize(it->second.part.size)) &&
           !(shape==Shape::cylinder && cylinderSize(it->second.part.size)) &&
           !(shape==Shape::capsule && capsuleSize(it->second.part.size))) return false;
        it->second.part.shape=shape;
        return true;
    }
    static double mass(const PartProperties& p) {
        const double volume=p.size.x*p.size.y*p.size.z;
        if(p.shape==Shape::capsule) {
            const double r=p.size.x/2, length=p.size.y-p.size.x;
            return (p.material?p.material->density:1000)*3.14159265358979323846*r*r*(length+4*r/3);
        }
        return (p.material?p.material->density:1000)*volume*(p.shape==Shape::sphere?0.523598775598298873:p.shape==Shape::cylinder?0.78539816339744831:1.0);
    }
    Assembly assembly(Id id) const {
        Assembly result;
        int priority=0;
        auto members=topology().connected(id);
        if(members.size()==1) {
            const auto& p=nodes_.at(id).part;
            return {id,mass(p),p.position,p.velocity,p.angularVelocity,p.anchored};
        }
        for(auto member:members) {
            const auto& p=nodes_.at(member).part;
            if(!result.root || (p.anchored && !result.anchored) ||
               (p.anchored==result.anchored && (p.rootPriority>priority ||
                (p.rootPriority==priority && member<result.root)))) {
                priority=p.rootPriority;
                result.root=member;
                result.anchored=p.anchored;
                result.spin=p.angularVelocity;
            }
            double m=mass(p);
            result.mass+=m;
            auto accumulate=[&](Vector3& sum,Vector3 v) {
                sum.x+=v.x*m; sum.y+=v.y*m; sum.z+=v.z*m;
            };
            accumulate(result.center,p.position);
            accumulate(result.velocity,p.velocity);
        }
        for(auto v:{&result.center,&result.velocity}) {
            v->x/=result.mass; v->y/=result.mass; v->z/=result.mass;
        }
        return result;
    }
    std::optional<Property> getProperty(Id id,std::string_view key) const {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        const auto& n=it->second;
        if(key=="Name") return Property{n.name};
        if(key=="Gravity" && n.kind==Kind::service && n.name=="Workspace") return Property{gravity_};
        if(key=="UserId" && n.kind==Kind::player) return Property{static_cast<double>(n.userId)};
        if((n.constraint() || n.kind==Kind::mechanism) && key=="Enabled") return Property{n.enabled};
        if(n.kind==Kind::mechanism) return mechanismProperty(n,key);
        if(n.kind==Kind::attachment) return attachmentProperty(n,key);
        if(n.kind==Kind::part && key=="CFrame") return Property{partFrame(id)};
        if(n.constraint() && key=="Active") return Property{active(n,workspaceId())};
        if(n.kind!=Kind::part) return {};
        const auto& p=n.part;
        if(key=="RootPriority") return Property{static_cast<double>(p.rootPriority)};
        if(key=="CollisionGroup") return Property{p.collisionGroup};
        if(key=="Position") return Property{p.position};
        if(key=="Orientation") return Property{p.orientation};
        if(key=="AssemblyLinearVelocity") return Property{p.velocity};
        if(key=="AssemblyAngularVelocity") return Property{p.angularVelocity};
        if(key=="Size") return Property{p.size};
        if(key=="Color") return Property{p.color};
        if(key=="Anchored") return Property{p.anchored};
        if(key=="CanCollide") return Property{p.canCollide};
        if(key=="CanQuery") return Property{p.canQuery};
        if(key=="CanTouch") return Property{p.canTouch};
        if(key=="AllowSleep") return Property{p.allowSleep};
        if(key=="Sleeping") return Property{p.sleeping};
        if(key=="Transparency") return Property{p.transparency};
        if(key=="Reflectance") return Property{p.reflectance};
        return {};
    }
    bool setProperty(Id id,std::string_view key,const Property& value) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || id==root()) return false;
        if(it->second.kind==Kind::service && it->second.name=="Workspace" && key=="Gravity") {
            auto v=std::get_if<double>(&value);
            if(!v || !std::isfinite(*v) || std::abs(*v)>10000) return false;
            gravity_=*v; return true;
        }
        if(it->second.kind==Kind::service || it->second.kind==Kind::player) return false;
        auto& n=it->second;
        if(key=="Name") {
            auto s=std::get_if<std::string>(&value);
            if(!s || s->empty() || s->size()>128 || s->find('\0')!=std::string::npos) return false;
            n.name=*s; return true;
        }
        if((n.constraint() || n.kind==Kind::mechanism) && key=="Enabled") {
            auto flag=std::get_if<bool>(&value);
            if(!flag) return false;
            n.enabled=*flag;
            return true;
        }
        if(n.kind==Kind::mechanism) return setMechanism(mechanisms_.at(id),key,value);
        if(n.kind==Kind::attachment) return setAttachment(n,key,value);
        if(n.kind!=Kind::part) return false;
        if(key=="CFrame") {
            auto f=std::get_if<Frame>(&value);
            if(!f || !validFrame(*f)) return false;
            n.part.position=f->p;
            n.part.orientation=f->degrees();
            return true;
        }
        auto& p=n.part;
        if(key=="RootPriority") {
            auto v=std::get_if<double>(&value);
            if(!v || *v < -127 || *v > 127 || std::floor(*v)!=*v) return false;
            p.rootPriority=static_cast<int>(*v);
            return true;
        }
        if(key=="CollisionGroup") {
            auto v=std::get_if<std::string>(&value);
            if(!v || !collisionGroups_.contains(*v)) return false;
            p.collisionGroup=*v; return true;
        }
        auto unit=[](double v){return std::isfinite(v)&&v>=0&&v<=1;};
        if(key=="Position" || key=="Orientation" || key=="Size" || key=="AssemblyLinearVelocity" || key=="AssemblyAngularVelocity") {
            auto v=std::get_if<Vector3>(&value);
            if(!v || !std::isfinite(v->x)||!std::isfinite(v->y)||!std::isfinite(v->z)) return false;
            if(key=="Size") {
                if(v->x<=0||v->y<=0||v->z<=0 || (p.shape==Shape::sphere && !sphereSize(*v)) || (p.shape==Shape::cylinder && !cylinderSize(*v)) || (p.shape==Shape::capsule && !capsuleSize(*v))) return false;
                p.size=*v;
            } else if(key=="AssemblyLinearVelocity" || key=="AssemblyAngularVelocity") {
                if(std::abs(v->x)>10000||std::abs(v->y)>10000||std::abs(v->z)>10000) return false;
                (key=="AssemblyLinearVelocity"?p.velocity:p.angularVelocity)=*v;
            } else if(key=="Orientation") {
                p.orientation={std::remainder(v->x,360.0),std::remainder(v->y,360.0),std::remainder(v->z,360.0)};
            } else p.position=*v;
            return true;
        }
        if(key=="Color") {
            auto v=std::get_if<Color3>(&value);
            if(!v||!unit(v->r)||!unit(v->g)||!unit(v->b)) return false;
            p.color=*v; return true;
        }
        if(key=="CanTouch" || key=="AllowSleep") {
            auto v=std::get_if<bool>(&value);
            if(!v) return false;
            (key=="CanTouch"?p.canTouch:p.allowSleep)=*v;
            return true;
        }
        if(key=="Anchored"||key=="CanCollide"||key=="CanQuery") {
            auto v=std::get_if<bool>(&value); if(!v) return false;
            if(key=="Anchored" && *v) { p.pendingImpulse={}; p.pendingAngular={}; }
            (key=="Anchored"?p.anchored:key=="CanQuery"?p.canQuery:p.canCollide)=*v; return true;
        }
        if(key=="Transparency"||key=="Reflectance") {
            auto v=std::get_if<double>(&value); if(!v||!unit(*v)) return false;
            (key=="Transparency"?p.transparency:p.reflectance)=*v; return true;
        }
        return false;
    }
    struct Impulses { Vector3 linear{}, angular{}; };
    bool applyImpulse(Id id,Vector3 impulse,Vector3 angular={0,0,0}) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return false;
        auto& p=it->second.part;
        auto sum=[](Vector3 a,Vector3 b){return Vector3{a.x+b.x,a.y+b.y,a.z+b.z};};
        auto valid=[](Vector3 v){return std::abs(v.x)<=1e12 && std::abs(v.y)<=1e12 && std::abs(v.z)<=1e12;};
        auto v=sum(p.pendingImpulse,impulse),w=sum(p.pendingAngular,angular);
        if(!valid(v) || !valid(w)) return false;
        if(!p.anchored) { p.pendingImpulse=v; p.pendingAngular=w; }
        return true;
    }
    Impulses takeImpulses(Id id) {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        auto& p=it->second.part;
        Impulses result{p.pendingImpulse,p.pendingAngular};
        p.pendingImpulse={};
        p.pendingAngular={};
        return result;
    }
    Vector3 takeImpulse(Id id) {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        auto v=it->second.part.pendingImpulse;
        it->second.part.pendingImpulse={};
        return v;
    }
    unsigned collisionRevision() const { return revision_; }
    bool collisionAllowed(unsigned a,unsigned b) const {
        return a<32 && b<32 && !disabled_[a][b];
    }
    bool configureCollision(std::string_view a,std::string_view b,bool enabled) {
        auto x=collisionGroupId(a), y=collisionGroupId(b);
        if(!x || !y) return false;
        if(collisionAllowed(*x,*y)!=enabled) {
            disabled_[*x][*y]=disabled_[*y][*x]=!enabled;
            ++revision_;
        }
        return true;
    }
    const auto& collisionGroups() const { return collisionGroups_; }
    bool registerCollisionGroup(std::string_view name) {
        if(name.empty() || name.size()>100 || name.find('\0')!=std::string_view::npos || collisionGroups_.size()>=32) return false;
        if(collisionGroups_.contains(std::string(name))) return false;
        bool used[32]{};
        for(const auto& [key,id]:collisionGroups_) used[id]=true;
        for(unsigned id=1;id<32;++id) if(!used[id]) {
            collisionGroups_.emplace(std::string(name),id);
            ++revision_;
            return true;
        }
        return false;
    }
    bool renameCollisionGroup(std::string_view oldName,std::string_view newName) {
        if(oldName=="Default" || newName.empty() || newName.size()>100 || newName.find('\0')!=std::string_view::npos) return false;
        auto it=collisionGroups_.find(std::string(oldName));
        if(it==collisionGroups_.end() || collisionGroups_.contains(std::string(newName))) return false;
        const std::string replacement(newName);
        collisionGroups_.emplace(replacement,it->second);
        for(auto& [id,node]:nodes_) if(node.kind==Kind::part && node.part.collisionGroup==oldName)
            node.part.collisionGroup=replacement;
        collisionGroups_.erase(it);
        ++revision_;
        return true;
    }
    bool unregisterCollisionGroup(std::string_view name) {
        if(name=="Default") return false;
        auto it=collisionGroups_.find(std::string(name));
        if(it==collisionGroups_.end()) return false;
        const auto group=it->second;
        for(auto& [id,node]:nodes_) if(node.kind==Kind::part && node.part.collisionGroup==name)
            node.part.collisionGroup="Default";
        for(unsigned i=0;i<32;++i) disabled_[group][i]=disabled_[i][group]=false;
        collisionGroups_.erase(it);
        ++revision_;
        return true;
    }
    std::optional<unsigned> collisionGroupId(std::string_view name) const {
        auto it=collisionGroups_.find(std::string(name));
        if(it==collisionGroups_.end()) return {};
        return it->second;
    }
    std::optional<Id> getService(std::string_view name) {
        if(name!="Workspace" && name!="Players" && name!="Lighting" &&
           name!="ReplicatedStorage" && name!="ServerStorage" && name!="RunService" && name!="ServerScriptService" && name!="StarterGui" && name!="StarterPlayer" && name!="PhysicsService") return {};
        for(const auto& [id,n]:nodes_)
            if(n.kind==Kind::service && n.name==name) return id;
        if(nodes_.size()>=capacity_ || next_==std::numeric_limits<Id>::max()) return {};
        const auto id=next_;
        nodes_.emplace(id,Instance{id,Kind::service,std::string(name),root()});
        ++next_;
        return id;
    }
    std::optional<Id> playerByUserId(std::uint64_t userId) const {
        for(const auto& [id,n]:nodes_) if(n.kind==Kind::player && n.userId==userId) return id;
        return {};
    }
    std::vector<Id> players() const {
        std::vector<Id> out;
        for(const auto& [id,n]:nodes_) if(n.kind==Kind::player) out.push_back(id);
        return out;
    }
    std::optional<Id> addPlayer(std::uint64_t userId,std::string_view name) {
        if(!userId || userId>9007199254740991ULL || name.empty() || name.size()>128 ||
            name.find('\0')!=std::string_view::npos || playerByUserId(userId) ||
            players().size()>=64 || capacity_-nodes_.size()<1) return {};
        auto service=getService("Players");
        if(!service || nodes_.size()>=capacity_ || next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_++;
        nodes_.emplace(id,Instance{id,Kind::player,std::string(name),*service,{},userId});
        return id;
    }
    bool removePlayer(std::uint64_t userId) {
        auto id=playerByUserId(userId);
        if(!id) return false;
        for(auto child:descendants(*id)) eraseNode(child);
        nodes_.erase(*id);
        return true;
    }
    bool destroy(Id id) {
        if (id==root() || !nodes_.contains(id) || (nodes_.at(id).kind==Kind::service || nodes_.at(id).kind==Kind::player)) return false;
        const auto subtree=descendants(id);
        for (auto child:subtree) eraseNode(child);
        eraseNode(id);
        return true;
    }
private:
#include "mechanism_properties.inc"
    std::map<Id,Mechanism> mechanisms_;
    friend class ContactTracker;
    PartProperties& physicsState(Id id) { return nodes_.at(id).part; }
    Edges touches_,delivered_;
    std::set<Id> touchObservers_,retiredSignals_;
    void recordTouches(Edges pairs) { touches_=std::move(pairs); }
    void eraseNode(Id id) {
        if(touchObservers_.erase(id)) retiredSignals_.insert(id);
        mechanisms_.erase(id);
        nodes_.erase(id);
    }
    unsigned revision_=0;
    bool disabled_[32][32]{};
    std::map<std::string,unsigned> collisionGroups_{{"Default",0}};
    double gravity_=196.2;
    std::size_t capacity_;
    Id next_=2;
    std::map<Id,Instance> nodes_;
};
}
