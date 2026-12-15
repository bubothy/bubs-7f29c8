#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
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
    enum class Kind { root, folder, model, part, service, player };
    struct Vector3 { double x,y,z; bool operator==(const Vector3&) const = default; };
    struct Color3 { double r,g,b; bool operator==(const Color3&) const = default; };
    using Property=std::variant<std::string,bool,double,Vector3,Color3>;
    struct PartProperties {
        Vector3 pendingImpulse{};
        Vector3 position{0,0,0}, size{4,1,2}, velocity{0,0,0}, angularVelocity{0,0,0}, orientation{0,0,0};
        std::string collisionGroup="Default";
        Color3 color{0.64,0.64,0.64};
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
        if ((kind!=Kind::folder && kind!=Kind::model && kind!=Kind::part) ||
            name.empty() || name.size()>128 || name.find('\0')!=std::string_view::npos ||
            nodes_.size()>=capacity_ || !nodes_.contains(parent) ||
            next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_;
        nodes_.emplace(id,Instance{id,kind,std::string(name),parent});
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
    std::optional<Property> getProperty(Id id,std::string_view key) const {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        const auto& n=it->second;
        if(key=="Name") return Property{n.name};
        if(key=="Gravity" && n.kind==Kind::service && n.name=="Workspace") return Property{gravity_};
        if(key=="UserId" && n.kind==Kind::player) return Property{static_cast<double>(n.userId)};
        if(n.kind!=Kind::part) return {};
        const auto& p=n.part;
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
        if(n.kind!=Kind::part) return false;
        auto& p=n.part;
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
                if(v->x<=0||v->y<=0||v->z<=0) return false;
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
        if(key=="Anchored"||key=="CanCollide"||key=="CanQuery") {
            auto v=std::get_if<bool>(&value); if(!v) return false;
            if(key=="Anchored" && *v) p.pendingImpulse={};
            (key=="Anchored"?p.anchored:key=="CanQuery"?p.canQuery:p.canCollide)=*v; return true;
        }
        if(key=="Transparency"||key=="Reflectance") {
            auto v=std::get_if<double>(&value); if(!v||!unit(*v)) return false;
            (key=="Transparency"?p.transparency:p.reflectance)=*v; return true;
        }
        return false;
    }
    bool applyImpulse(Id id,Vector3 impulse) {
        auto it=nodes_.find(id);
        if(it==nodes_.end() || it->second.kind!=Kind::part) return false;
        auto& p=it->second.part;
        if(p.anchored) return true;
        auto& v=p.pendingImpulse;
        Vector3 sum{v.x+impulse.x,v.y+impulse.y,v.z+impulse.z};
        if(!(std::abs(sum.x)<=1e12 && std::abs(sum.y)<=1e12 && std::abs(sum.z)<=1e12)) return false;
        v=sum;
        return true;
    }
    Vector3 takeImpulse(Id id) {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        auto result=it->second.part.pendingImpulse;
        it->second.part.pendingImpulse={};
        return result;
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
        return collisionGroups_.emplace(std::string(name),static_cast<unsigned>(collisionGroups_.size())).second;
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
        for(auto child:descendants(*id)) nodes_.erase(child);
        nodes_.erase(*id);
        return true;
    }
    bool destroy(Id id) {
        if (id==root() || !nodes_.contains(id) || (nodes_.at(id).kind==Kind::service || nodes_.at(id).kind==Kind::player)) return false;
        const auto subtree=descendants(id);
        for (auto child:subtree) nodes_.erase(child);
        nodes_.erase(id);
        return true;
    }
private:
    unsigned revision_=0;
    bool disabled_[32][32]{};
    std::map<std::string,unsigned> collisionGroups_{{"Default",0}};
    double gravity_=196.2;
    std::size_t capacity_;
    Id next_=2;
    std::map<Id,Instance> nodes_;
};
}
