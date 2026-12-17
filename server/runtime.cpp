#include <map>
#include <cstring>
#include "runtime.h"
#include "script_signal.h"
#include "task_dispatch.h"
#include "datamodel.h"
#include "spatial.h"
#include <memory>
#include <cstdlib>
#include <algorithm>
#include <Luau/Compiler.h>
#include <lua.h>
#include <lualib.h>
namespace rcc {
namespace {
// Experimental native bridge. The owner must outlive the VM.
int worldSize(lua_State* L) {
    auto* world = static_cast<DataModel*>(lua_touserdata(L, lua_upvalueindex(1)));
    lua_pushnumber(L, static_cast<double>(world->size()));
    return 1;
}
// Handles store IDs, never pointers to individual registry records.
struct InstanceHandle { DataModel* world; DataModel::Id id; };
int instanceAlive(lua_State* L) {
    auto* h = static_cast<InstanceHandle*>(luaL_checkudata(L, 1, "rcc.Instance"));
    lua_pushboolean(L, h->world->get(h->id).has_value());
    return 1;
}
void pushInstance(lua_State* L, DataModel* world, DataModel::Id id) {
    auto* h = static_cast<InstanceHandle*>(lua_newuserdata(L, sizeof(InstanceHandle)));
    *h = InstanceHandle{world, id};
    luaL_getmetatable(L, "rcc.Instance");
    lua_setmetatable(L, -2);
}
int instanceNew(lua_State* L) {
    auto* world = static_cast<DataModel*>(lua_touserdata(L, lua_upvalueindex(1)));
    size_t length = 0;
    if (lua_type(L, 1) != LUA_TSTRING) luaL_error(L, "class name must be a string");
    const char* name = luaL_checklstring(L, 1, &length);
    const std::string_view cls(name, length);
    DataModel::Kind kind;
    if (cls == "Folder") kind = DataModel::Kind::folder;
    else if (cls == "Model") kind = DataModel::Kind::model;
    else if (cls == "Attachment") kind = DataModel::Kind::attachment;
    else if (Mechanism::supported(cls)) kind = DataModel::Kind::mechanism;
    else if (cls == "WeldConstraint") kind = DataModel::Kind::weld;
    else if (cls == "NoCollisionConstraint") kind = DataModel::Kind::noCollision;
    else if (cls == "Part") kind = DataModel::Kind::part;
    else { luaL_error(L, "unsupported instance class"); return 0; }
    auto parent = world->root();
    if (!lua_isnoneornil(L, 2)) {
        auto* h = static_cast<InstanceHandle*>(luaL_checkudata(L, 2, "rcc.Instance"));
        if (h->world != world || !world->get(h->id)) luaL_error(L, "invalid parent");
        parent = h->id;
    }
    // Allocate the handle before mutating the native registry.
    pushInstance(L, world, 0);
    auto* handle = static_cast<InstanceHandle*>(lua_touserdata(L, -1));
    auto id = world->create(kind, cls, parent);
    if (!id) luaL_error(L, "instance creation rejected");
    handle->id = *id;
    return 1;
}
int instanceChild(lua_State* L);
InstanceHandle* liveHandle(lua_State* L, int index) {
    auto* h=static_cast<InstanceHandle*>(luaL_checkudata(L,index,"rcc.Instance"));
    if(!h->world->get(h->id)) luaL_error(L,"destroyed instance");
    return h;
}
int instanceList(lua_State* L, bool recursive) {
    auto* h=liveHandle(L,1);
    auto ids=recursive?h->world->descendants(h->id):h->world->children(h->id);
    lua_createtable(L,static_cast<int>(ids.size()),0);
    int i=1;
    for(auto id:ids) { pushInstance(L,h->world,id); lua_rawseti(L,-2,i++); }
    return 1;
}
int instanceChildren(lua_State* L) { return instanceList(L,false); }
int instanceDescendants(lua_State* L) { return instanceList(L,true); }
int instanceDestroy(lua_State* L) {
    auto* h=liveHandle(L,1);
    if(!h->world->destroy(h->id)) luaL_error(L,"destruction rejected");
    return 0;
}
int instanceIsDescendant(lua_State* L) {
    auto* h=liveHandle(L,1);
    auto* a=liveHandle(L,2);
    lua_pushboolean(L,h->world==a->world && h->world->isDescendantOf(h->id,a->id));
    return 1;
}
int instanceIsA(lua_State* L) {
    auto* h=liveHandle(L,1);
    size_t n=0;
    if(lua_type(L,2)!=LUA_TSTRING) luaL_error(L,"class must be a string");
    const char* s=luaL_checklstring(L,2,&n);
    const std::string_view cls(s,n);
    bool match=false;
    {
        auto node=h->world->get(h->id);
        using K=DataModel::Kind;
        match=cls=="Instance" || (node->kind==K::root && cls=="DataModel") ||
            (node->kind==K::folder && cls=="Folder") || (node->kind==K::model && cls=="Model") ||
            (node->kind==K::attachment && cls=="Attachment") ||
            (node->kind==K::mechanism && (cls=="Constraint" || cls==h->world->mechanism(h->id)->kind)) ||
            (node->kind==K::weld && cls=="WeldConstraint") ||
            (node->kind==K::noCollision && cls=="NoCollisionConstraint") ||
            (node->kind==K::part && (cls=="Part" || cls=="BasePart")) ||
            (node->kind==K::service && cls==node->name) || (node->kind==K::player && cls=="Player");
    }
    lua_pushboolean(L,match);
    return 1;
}
int instanceService(lua_State* L) {
    auto* h=liveHandle(L,1);
    if(h->id!=h->world->root()) luaL_error(L,"GetService requires DataModel");
    size_t n=0;
    if(lua_type(L,2)!=LUA_TSTRING) luaL_error(L,"service name must be a string");
    const char* s=luaL_checklstring(L,2,&n);
    pushInstance(L,h->world,0);
    auto* out=static_cast<InstanceHandle*>(lua_touserdata(L,-1));
    auto id=h->world->getService(std::string_view(s,n));
    if(!id) luaL_error(L,"service unavailable");
    out->id=*id;
    return 1;
}
using V=DataModel::Vector3;
using C=DataModel::Color3;
template<class T> T value(lua_State* L,int i,const char* name) { return *static_cast<T*>(luaL_checkudata(L,i,name)); }
template<class T> void pushValue(lua_State* L,T v,const char* name) {
    *static_cast<T*>(lua_newuserdata(L,sizeof(T)))=v;
    luaL_getmetatable(L,name); lua_setmetatable(L,-2);
}
bool hasType(lua_State* L,int i,const char* name) {
    if(lua_type(L,i)!=LUA_TUSERDATA || !lua_getmetatable(L,i)) return false;
    luaL_getmetatable(L,name); bool same=lua_rawequal(L,-1,-2); lua_pop(L,2); return same;
}
double number(lua_State* L,int i) {
    if(lua_type(L,i)!=LUA_TNUMBER) luaL_error(L,"number required");
    double n=lua_tonumber(L,i); if(!std::isfinite(n)) luaL_error(L,"finite number required"); return n;
}
void pushVector(lua_State* L,V v) {
    if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)) luaL_error(L,"vector overflow");
    pushValue(L,v,"rcc.Vector3");
}
int vectorNew(lua_State* L) { if(lua_gettop(L)==0) pushVector(L,{0,0,0}); else pushVector(L,{number(L,1),number(L,2),number(L,3)}); return 1; }
int vectorIndex(lua_State* L) {
    auto v=value<V>(L,1,"rcc.Vector3"); size_t n=0; const char* s=luaL_checklstring(L,2,&n); std::string_view k(s,n);
    if(k=="X") lua_pushnumber(L,v.x); else if(k=="Y") lua_pushnumber(L,v.y); else if(k=="Z") lua_pushnumber(L,v.z);
    else if(k=="Magnitude") { double m=std::hypot(v.x,v.y,v.z); if(!std::isfinite(m)) luaL_error(L,"magnitude overflow"); lua_pushnumber(L,m); }
    else if(k=="Unit") { double scale=std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)}); if(scale==0) luaL_error(L,"zero vector"); V u{v.x/scale,v.y/scale,v.z/scale}; double m=std::hypot(u.x,u.y,u.z); pushVector(L,{u.x/m,u.y/m,u.z/m}); }
    else luaL_error(L,"unknown vector member"); return 1;
}
int vectorAdd(lua_State* L) { auto a=value<V>(L,1,"rcc.Vector3"),b=value<V>(L,2,"rcc.Vector3"); pushVector(L,{a.x+b.x,a.y+b.y,a.z+b.z}); return 1; }
int vectorSub(lua_State* L) { auto a=value<V>(L,1,"rcc.Vector3"),b=value<V>(L,2,"rcc.Vector3"); pushVector(L,{a.x-b.x,a.y-b.y,a.z-b.z}); return 1; }
int vectorMul(lua_State* L) { int i=lua_type(L,1)==LUA_TNUMBER?2:1; auto a=value<V>(L,i,"rcc.Vector3"); double b=number(L,3-i); pushVector(L,{a.x*b,a.y*b,a.z*b}); return 1; }
int vectorDiv(lua_State* L) { auto a=value<V>(L,1,"rcc.Vector3"); double b=number(L,2); if(b==0) luaL_error(L,"division by zero"); pushVector(L,{a.x/b,a.y/b,a.z/b}); return 1; }
int vectorEq(lua_State* L) { lua_pushboolean(L,value<V>(L,1,"rcc.Vector3")==value<V>(L,2,"rcc.Vector3")); return 1; }
int colorMake(lua_State* L,double max) { C c{number(L,1),number(L,2),number(L,3)}; if(c.r<0||c.g<0||c.b<0||c.r>max||c.g>max||c.b>max) luaL_error(L,"color out of range"); pushValue(L,C{c.r/max,c.g/max,c.b/max},"rcc.Color3"); return 1; }
int colorNew(lua_State* L) { if(lua_gettop(L)==0) { pushValue(L,C{0,0,0},"rcc.Color3"); return 1; } return colorMake(L,1); }
int colorRGB(lua_State* L) { return colorMake(L,255); }
int colorIndex(lua_State* L) { auto c=value<C>(L,1,"rcc.Color3"); size_t n=0; const char* s=luaL_checklstring(L,2,&n); std::string_view k(s,n); if(k=="R") lua_pushnumber(L,c.r); else if(k=="G") lua_pushnumber(L,c.g); else if(k=="B") lua_pushnumber(L,c.b); else luaL_error(L,"unknown color member"); return 1; }
int colorEq(lua_State* L) { lua_pushboolean(L,value<C>(L,1,"rcc.Color3")==value<C>(L,2,"rcc.Color3")); return 1; }
int vector2New(lua_State* L) {
    V2 v{};
    if(lua_gettop(L)!=0) v={number(L,1),number(L,2)};
    pushValue(L,v,"rcc.Vector2");
    return 1;
}
int vector2Index(lua_State* L) {
    auto v=value<V2>(L,1,"rcc.Vector2");
    size_t n;
    auto key=luaL_checklstring(L,2,&n);
    auto name=std::string_view(key,n);
    if(name=="X") lua_pushnumber(L,v.x);
    else if(name=="Y") lua_pushnumber(L,v.y);
    else if(name=="Magnitude") lua_pushnumber(L,std::hypot(v.x,v.y));
    else luaL_error(L,"unknown Vector2 member");
    return 1;
}
int vector2Eq(lua_State* L) {
    lua_pushboolean(L,value<V2>(L,1,"rcc.Vector2")==value<V2>(L,2,"rcc.Vector2"));
    return 1;
}
void registerValues(lua_State* L) {
    luaL_newmetatable(L,"rcc.Vector2");
    lua_pushstring(L,"Vector2"); lua_setfield(L,-2,"__metatable");
    lua_pushcfunction(L,vector2Index,"vector2Index"); lua_setfield(L,-2,"__index");
    lua_pushcfunction(L,vector2Eq,"vector2Eq"); lua_setfield(L,-2,"__eq");
    lua_setreadonly(L,-1,true); lua_pop(L,1);
    lua_newtable(L);
    lua_pushcfunction(L,vector2New,"Vector2.new"); lua_setfield(L,-2,"new");
    pushValue(L,V2{},"rcc.Vector2"); lua_setfield(L,-2,"zero");
    lua_setreadonly(L,-1,true); lua_setglobal(L,"Vector2");
    luaL_newmetatable(L,"rcc.Vector3");
    lua_pushstring(L,"Vector3"); lua_setfield(L,-2,"__metatable");
    lua_pushcfunction(L,vectorIndex,"vectorIndex"); lua_setfield(L,-2,"__index");
    lua_pushcfunction(L,vectorAdd,"vectorAdd"); lua_setfield(L,-2,"__add");
    lua_pushcfunction(L,vectorSub,"vectorSub"); lua_setfield(L,-2,"__sub");
    lua_pushcfunction(L,vectorMul,"vectorMul"); lua_setfield(L,-2,"__mul");
    lua_pushcfunction(L,vectorDiv,"vectorDiv"); lua_setfield(L,-2,"__div");
    lua_pushcfunction(L,vectorEq,"vectorEq"); lua_setfield(L,-2,"__eq");
    lua_setreadonly(L,-1,true); lua_pop(L,1);
    lua_newtable(L); lua_pushcfunction(L,vectorNew,"Vector3.new"); lua_setfield(L,-2,"new"); lua_setreadonly(L,-1,true); lua_setglobal(L,"Vector3");
    luaL_newmetatable(L,"rcc.Color3"); lua_pushstring(L,"Color3"); lua_setfield(L,-2,"__metatable");
    lua_pushcfunction(L,colorIndex,"colorIndex"); lua_setfield(L,-2,"__index");
    lua_pushcfunction(L,colorEq,"colorEq"); lua_setfield(L,-2,"__eq");
    lua_setreadonly(L,-1,true); lua_pop(L,1);
    lua_newtable(L); lua_pushcfunction(L,colorNew,"Color3.new"); lua_setfield(L,-2,"new"); lua_pushcfunction(L,colorRGB,"Color3.fromRGB"); lua_setfield(L,-2,"fromRGB"); lua_setreadonly(L,-1,true); lua_setglobal(L,"Color3");
}
int playersList(lua_State* L) {
    auto* h=liveHandle(L,1);
    { auto n=h->world->get(h->id); if(n->kind!=DataModel::Kind::service || n->name!="Players") luaL_error(L,"Players receiver required"); }
    auto ids=h->world->players();
    lua_createtable(L,static_cast<int>(ids.size()),0);
    int i=1;
    for(auto id:ids) { pushInstance(L,h->world,id); lua_rawseti(L,-2,i++); }
    return 1;
}
int playersLookup(lua_State* L) {
    auto* h=liveHandle(L,1);
    { auto n=h->world->get(h->id); if(n->kind!=DataModel::Kind::service || n->name!="Players") luaL_error(L,"Players receiver required"); }
    double uid=number(L,2);
    if(uid<1 || uid>9007199254740991.0 || std::floor(uid)!=uid) luaL_error(L,"invalid user ID");
    auto id=h->world->playerByUserId(static_cast<std::uint64_t>(uid));
    if(id) pushInstance(L,h->world,*id); else lua_pushnil(L);
    return 1;
}
void installMechanismEnums(lua_State* L) {
    auto add=[&](const char* group,std::initializer_list<const char*> names) {
        lua_newtable(L);
        for(auto name:names) { lua_pushstring(L,name); lua_setfield(L,-2,name); }
        lua_setreadonly(L,-1,true);
        lua_setfield(L,-2,group);
    };
    add("VelocityConstraintMode",{"Vector","Line","Plane"});
    add("ForceLimitMode",{"Magnitude","PerAxis"});
    add("RotationOrder",{"XYZ","XZY","YXZ","YZX","ZXY","ZYX"});
    add("ActuatorType",{"None","Motor","Servo"});
    add("ActuatorRelativeTo",{"World","Attachment0","Attachment1"});
    add("PositionAlignmentMode",{"OneAttachment","TwoAttachment"});
    add("OrientationAlignmentMode",{"OneAttachment","TwoAttachment"});
}
#include "frame_bindings.inc"
#include "physics_bindings.inc"
#include "contact_bindings.inc"
int instanceIndex(lua_State* L) {
    auto* h = static_cast<InstanceHandle*>(luaL_checkudata(L, 1, "rcc.Instance"));
    size_t len=0;
    if(lua_type(L,2)!=LUA_TSTRING) luaL_error(L,"property key must be a string");
    const char* key=luaL_checklstring(L,2,&len);
    liveHandle(L,1);
    const std::string_view method(key,len);
    if(method=="CustomPhysicalProperties" || method=="CurrentPhysicalProperties") {
        auto n=h->world->get(h->id);
        if(n->kind!=DataModel::Kind::part) luaL_error(L,"expected Part");
        if(method=="CustomPhysicalProperties" && !n->part.material) lua_pushnil(L);
        else pushValue(L,n->part.material.value_or(DataModel::PhysicalMaterial{}),materialType);
        return 1;
    }
    if(physicsMethod(L,h,method)) return 1;
    if((method=="Touched" || method=="TouchEnded" || method=="GetTouchingParts" || method=="WakeUp") &&
       matchesReceiver(h,"Part")) {
        if(method=="GetTouchingParts") lua_pushcfunction(L,touchingParts,"GetTouchingParts");
        else if(method=="WakeUp") lua_pushcfunction(L,wakePart,"WakeUp");
        else return touchSignal(L,h,method=="TouchEnded");
        return 1;
    }
    if(method=="FindFirstChild") { lua_pushcfunction(L,instanceChild,"FindFirstChild"); return 1; }
    if(method=="GetChildren") { lua_pushcfunction(L,instanceChildren,"GetChildren"); return 1; }
    if(method=="GetDescendants") { lua_pushcfunction(L,instanceDescendants,"GetDescendants"); return 1; }
    if(method=="Destroy") { lua_pushcfunction(L,instanceDestroy,"Destroy"); return 1; }
    if(method=="IsA") { lua_pushcfunction(L,instanceIsA,"IsA"); return 1; }
    if(method=="IsDescendantOf") { lua_pushcfunction(L,instanceIsDescendant,"IsDescendantOf"); return 1; }
    if(method=="GetService" && h->id==h->world->root()) { lua_pushcfunction(L,instanceService,"GetService"); return 1; }
    if(method=="Parent" || method=="ClassName" || method=="GetPlayers" || method=="GetPlayerByUserId") {
        auto n=h->world->get(h->id);
        if(method=="Parent") { if(n->parent) pushInstance(L,h->world,*n->parent); else lua_pushnil(L); return 1; }
        if(method=="ClassName") {
            using K=DataModel::Kind;
            const char* cls=n->name.c_str();
            switch(n->kind) {
                case K::root: cls="DataModel"; break;
                case K::folder: cls="Folder"; break;
                case K::model: cls="Model"; break;
                case K::part: cls="Part"; break;
                case K::player: cls="Player"; break;
                case K::weld: cls="WeldConstraint"; break;
                case K::noCollision: cls="NoCollisionConstraint"; break;
                case K::attachment: cls="Attachment"; break;
                case K::mechanism: cls=h->world->mechanism(h->id)->kind.c_str(); break;
                case K::service: break;
            }
            lua_pushstring(L,cls); return 1;
        }
        if(n->kind==DataModel::Kind::service && n->name=="Players") {
            if(method=="GetPlayers") lua_pushcfunction(L,playersList,"GetPlayers");
            else lua_pushcfunction(L,playersLookup,"GetPlayerByUserId");
            return 1;
        }
    }
    if(method=="PlayerAdded" || method=="PlayerRemoving") {
        auto node=h->world->get(h->id);
        if(node && node->kind==DataModel::Kind::service && node->name=="Players") {
            lua_pushvalue(L,lua_upvalueindex(method=="PlayerAdded"?2:3));
            return 1;
        }
    }
    if(method=="Heartbeat") {
        auto node=h->world->get(h->id);
        if(node && node->kind==DataModel::Kind::service && node->name=="RunService") {
            lua_pushvalue(L,lua_upvalueindex(1));
            return 1;
        }
    }
    if(method=="Attachment0" || method=="Attachment1") {
        auto n=h->world->get(h->id);
        if(n->kind==DataModel::Kind::mechanism) {
            auto id=method=="Attachment0"?n->part0:n->part1;
            if(h->world->get(id)) pushInstance(L,h->world,id);
            else lua_pushnil(L);
            return 1;
        }
    }
    if(method=="Part0" || method=="Part1") {
        auto n=h->world->get(h->id);
        if(n->constraint()) {
            auto id=method=="Part0"?n->part0:n->part1;
            if(h->world->get(id)) pushInstance(L,h->world,id);
            else lua_pushnil(L);
            return 1;
        }
    }
    if(method.starts_with("Assembly") && h->world->get(h->id)->kind==DataModel::Kind::part) {
        auto a=h->world->assembly(h->id);
        if(method=="AssemblyRootPart") { pushInstance(L,h->world,a.root); return 1; }
        if(method=="AssemblyMass") { lua_pushnumber(L,a.anchored?std::numeric_limits<double>::infinity():a.mass); return 1; }
        if(method=="AssemblyCenterOfMass") { pushVector(L,a.center); return 1; }
        if(method=="AssemblyLinearVelocity") { pushVector(L,a.velocity); return 1; }
        if(method=="AssemblyAngularVelocity") { pushVector(L,a.spin); return 1; }
    }
    auto p=h->world->getProperty(h->id,method);
    if(p) {
        if(auto s=std::get_if<std::string>(&*p)) { lua_pushlstring(L,s->data(),s->size()); return 1; }
        if(auto v=std::get_if<bool>(&*p)) { lua_pushboolean(L,*v); return 1; }
        if(auto v=std::get_if<double>(&*p)) { lua_pushnumber(L,*v); return 1; }
        if(auto v=std::get_if<V>(&*p)) { pushVector(L,*v); return 1; }
        if(auto v=std::get_if<V2>(&*p)) { pushValue(L,*v,"rcc.Vector2"); return 1; }
        if(auto v=std::get_if<Frame>(&*p)) { pushFrame(L,*v); return 1; }
        if(auto v=std::get_if<C>(&*p)) { pushValue(L,*v,"rcc.Color3"); return 1; }
    }
    luaL_error(L,"unsupported property or destroyed instance");
    return 0;
}
int instanceNewIndex(lua_State* L) {
    auto* h=static_cast<InstanceHandle*>(luaL_checkudata(L,1,"rcc.Instance"));
    size_t len=0;
    if(lua_type(L,2)!=LUA_TSTRING) luaL_error(L,"property key must be a string");
    const char* key=luaL_checklstring(L,2,&len);
    std::string_view name(key,len);
    if(name=="CustomPhysicalProperties") {
        liveHandle(L,1);
        std::optional<DataModel::PhysicalMaterial> m;
        if(!lua_isnil(L,3)) m=value<DataModel::PhysicalMaterial>(L,3,materialType);
        if(!h->world->setPhysicalMaterial(h->id,m)) luaL_error(L,"invalid physical properties");
        return 0;
    }
    if(name=="Attachment0" || name=="Attachment1") {
        liveHandle(L,1);
        auto target=lua_isnil(L,3)?nullptr:liveHandle(L,3);
        if((target && target->world!=h->world) ||
           !h->world->attach(h->id,name=="Attachment1",target?target->id:0))
            luaL_error(L,"invalid attachment");
        return 0;
    }
    if(name=="Part0" || name=="Part1") {
        liveHandle(L,1);
        auto target=lua_isnil(L,3)?nullptr:liveHandle(L,3);
        if((target && target->world!=h->world) ||
           !h->world->endpoint(h->id,name=="Part1",target?target->id:0))
            luaL_error(L,"invalid constraint endpoint");
        return 0;
    }
    if(name=="Parent") {
        auto parent=liveHandle(L,3);
        if(parent->world!=h->world || !h->world->setParent(h->id,parent->id))
            luaL_error(L,"invalid parent");
        return 0;
    }
    if(name=="AssemblyLinearVelocity" || name=="AssemblyAngularVelocity") {
        liveHandle(L,1);
        auto v=value<V>(L,3,"rcc.Vector3");
        if(!setAssemblyVelocity(h,name,v)) luaL_error(L,"invalid assembly velocity");
        return 0;
    }
    bool ok=false;
    {
        DataModel::Property value;
        switch(lua_type(L,3)) {
            case LUA_TSTRING: { size_t n=0; const char* s=lua_tolstring(L,3,&n); if(n>128) break; value=std::string(s,n); ok=true; break; }
            case LUA_TBOOLEAN: value=bool(lua_toboolean(L,3)); ok=true; break;
            case LUA_TNUMBER: value=lua_tonumber(L,3); ok=true; break;
            case LUA_TUSERDATA:
                if(hasType(L,3,"rcc.Vector3")) { value=*static_cast<V*>(lua_touserdata(L,3)); ok=true; }
                else if(hasType(L,3,"rcc.Vector2")) { value=*static_cast<V2*>(lua_touserdata(L,3)); ok=true; }
                else if(hasType(L,3,"rcc.CFrame")) { value=*static_cast<Frame*>(lua_touserdata(L,3)); ok=true; }
                else if(hasType(L,3,"rcc.Color3")) { value=*static_cast<C*>(lua_touserdata(L,3)); ok=true; }
                break;
            default: break;
        }
        if(ok) ok=h->world->setProperty(h->id,std::string_view(key,len),value);
    }
    if(!ok) luaL_error(L,"property assignment rejected");
    return 0;
}
int instanceEqual(lua_State* L) {
    auto* a = static_cast<InstanceHandle*>(luaL_checkudata(L, 1, "rcc.Instance"));
    auto* b = static_cast<InstanceHandle*>(luaL_checkudata(L, 2, "rcc.Instance"));
    lua_pushboolean(L, a->world == b->world && a->id == b->id);
    return 1;
}
int instanceRoot(lua_State* L) {
    auto* world = static_cast<DataModel*>(lua_touserdata(L, lua_upvalueindex(1)));
    auto* h = static_cast<InstanceHandle*>(lua_newuserdata(L, sizeof(InstanceHandle)));
    *h = InstanceHandle{world, world->root()};
    luaL_getmetatable(L, "rcc.Instance");
    lua_setmetatable(L, -2);
    return 1;
}
int instanceChild(lua_State* L) {
    auto* h = static_cast<InstanceHandle*>(luaL_checkudata(L, 1, "rcc.Instance"));
    size_t length = 0;
    if(lua_type(L,2)!=LUA_TSTRING) luaL_error(L,"child name must be a string");
    const char* name = luaL_checklstring(L, 2, &length);
    if (!h->world->get(h->id)) luaL_error(L, "destroyed instance");
    auto id = h->world->findFirstChild(h->id, std::string_view(name, length));
    if (!id) { lua_pushnil(L); return 1; }
    auto* child = static_cast<InstanceHandle*>(lua_newuserdata(L, sizeof(InstanceHandle)));
    *child = InstanceHandle{h->world, *id};
    luaL_getmetatable(L, "rcc.Instance");
    lua_setmetatable(L, -2);
    return 1;
}
struct Budget { unsigned remaining = 100; bool exhausted = false; };
struct Memory {
    std::size_t used = 0;
    std::size_t peak = 0;
    std::size_t limit = 4 * 1024 * 1024;
    bool denied = false;
};
void* allocate(void* ud, void* ptr, std::size_t oldSize, std::size_t newSize) {
    auto& m = *static_cast<Memory*>(ud);
    if (!ptr) oldSize = 0;
    if (newSize == 0) {
        std::free(ptr);
        m.used -= oldSize;
        return nullptr;
    }
    if (newSize > oldSize && newSize - oldSize > m.limit - m.used) {
        m.denied = true;
        return nullptr;
    }
    void* result = std::realloc(ptr, newSize);
    if (result) {
        m.used = m.used - oldSize + newSize;
        m.peak = std::max(m.peak, m.used);
    }
    return result;
}
void interrupt(lua_State* L, int gc) {
    if (gc >= 0) return;
    auto* budget = static_cast<Budget*>(lua_callbacks(L)->userdata);
    if (budget && budget->remaining == 0) {
        budget->exhausted = true;
        luaL_error(L, "execution budget exceeded");
    }
    if (budget && budget->remaining > 0) --budget->remaining;
}
}
struct RuntimeSession::Impl {
    Config config;
    Budget budget;
    Memory memory;
    std::unique_ptr<lua_State, decltype(&lua_close)> state{nullptr, lua_close};
    int contactSignals = -1;
    int nativeFire = -1;
    int taskAdvance = -1;
    int playerFire[2] = {-1,-1};
    DataModel* worldOwner = nullptr;
    struct Thread { int ref=-1; lua_State* state=nullptr; std::uint64_t generation=0; };
    std::map<std::uint64_t, Thread> threads;
    std::uint64_t nextGeneration=1;
    bool valid = false;
    bool closed = false;
    bool failed = false;
    explicit Impl(Config c, DataModel* world) : config(c) {
        valid = c.memoryBytes >= 2 * 1024 * 1024 && c.memoryBytes <= 64 * 1024 * 1024 && c.interrupts >= 10 && c.interrupts <= 10000;
        if (!valid) return;
        memory.limit = c.memoryBytes;
        state.reset(lua_newstate(allocate, &memory));
        if (!state) return;
        auto* L = state.get();
        luaL_openlibs(L);
        registerValues(L);
        const auto signalCode = Luau::compile(scriptSignalSource);
        if (luau_load(L, "=engine-signal", signalCode.data(), signalCode.size(), 0) != 0 ||
            lua_pcall(L, 0, 1, 0) != 0) { state.reset(); return; }
        lua_getfield(L, -1, "new");
        if (lua_pcall(L, 0, 1, 0) != 0) { state.reset(); return; }
        lua_getfield(L, -1, "Fire");
        lua_pushvalue(L, -2);
        lua_pushcclosure(L, (+[](lua_State* L) -> int {
            lua_pushvalue(L, lua_upvalueindex(1));
            lua_pushvalue(L, lua_upvalueindex(2));
            lua_pushvalue(L, 1);
            lua_call(L, 2, 0);
            return 0;
        }), "nativeEmit", 2);
        nativeFire = lua_ref(L, -1);
        lua_pop(L, 1);
        lua_newtable(L);
        lua_getfield(L, -2, "Connect");
        lua_pushvalue(L, -3);
        lua_pushcclosure(L, (+[](lua_State* L) -> int {
            lua_pushvalue(L, lua_upvalueindex(1));
            lua_pushvalue(L, lua_upvalueindex(2));
            lua_pushvalue(L, 2);
            lua_call(L, 2, 1);
            return 1;
        }), "nativeConnect", 2);
        lua_setfield(L, -2, "Connect");
        lua_setreadonly(L, -1, true);
        lua_pushvalue(L, -1);
        const int heartbeatRef = lua_ref(L, -1);
        lua_pop(L, 1);
        lua_setglobal(L, "EngineEvent");
        lua_pop(L, 1);
        lua_setglobal(L, "Signal");
        if (world) {
            worldOwner=world;
            int playerPublic[2];
            const auto instanceSignalCode=Luau::compile(R"LUA(
local slots={}
local nextId,count=0,0
local closed=false
local public={}
function public:Connect(fn)
    assert(not closed and self==public and type(fn)=="function" and count<128 and nextId<2147483647)
    nextId+=1
    local id=nextId
    slots[id]=fn
    count+=1
    local connection={}
    function connection:Disconnect()
        assert(self==connection)
        if slots[id] then slots[id]=nil; count-=1 end
    end
    function connection:IsConnected()
        assert(self==connection)
        return slots[id]~=nil
    end
    return table.freeze(connection)
end
local function fire(instance)
    local ids={}
    for id in pairs(slots) do table.insert(ids,id) end
    table.sort(ids)
    for _,id in ipairs(ids) do
        if slots[id] then slots[id](instance) end
    end
end
local function close()
    closed=true
    table.clear(slots)
    count=0
end
return table.freeze(public),fire,close
)LUA");
            for(int i=0;i<2;++i) {
                if(luau_load(L,"=player-event",instanceSignalCode.data(),instanceSignalCode.size(),0)!=0 ||
                   lua_pcall(L,0,2,0)!=0) { state.reset(); return; }
                playerFire[i]=lua_ref(L,-1);
                lua_pop(L,1);
                playerPublic[i]=lua_ref(L,-1);
                lua_pop(L,1);
            }
            lua_pushlightuserdata(L, world);
            lua_pushcclosure(L, worldSize, "worldSize", 1);
            lua_setglobal(L, "worldSize");
            luaL_newmetatable(L, "rcc.Instance");
            lua_pushstring(L, "Instance");
            lua_setfield(L, -2, "__metatable");
            lua_pushcfunction(L, instanceEqual, "instanceEqual");
            lua_setfield(L, -2, "__eq");
            lua_getref(L, heartbeatRef);
            lua_getref(L,playerPublic[0]);
            lua_getref(L,playerPublic[1]);
            lua_newtable(L);
            contactSignals=lua_ref(L,-1);
            if(luau_load(L,"=touch-event",instanceSignalCode.data(),instanceSignalCode.size(),0)!=0) { state.reset(); return; }
            lua_pushcclosure(L, instanceIndex, "instanceIndex", 5);
            lua_unref(L,playerPublic[0]);
            lua_unref(L,playerPublic[1]);
            lua_setfield(L, -2, "__index");
            lua_pushcfunction(L, instanceNewIndex, "instanceNewIndex");
            lua_setfield(L, -2, "__newindex");
            lua_setreadonly(L, -1, true);
            lua_pop(L, 1);
            lua_pushlightuserdata(L, world);
            lua_pushcclosure(L, instanceRoot, "worldRoot", 1);
            lua_setglobal(L, "worldRoot");
            lua_pushcfunction(L, instanceAlive, "instanceAlive");
            lua_setglobal(L, "instanceAlive");
            lua_pushcfunction(L, instanceChild, "instanceChild");
            lua_setglobal(L, "instanceChild");
            lua_newtable(L);
            lua_pushlightuserdata(L, world);
            lua_pushcclosure(L, instanceNew, "Instance.new", 1);
            lua_setfield(L, -2, "new");
            lua_setreadonly(L, -1, true);
            lua_setglobal(L, "Instance");
            installQueries(L,world);
            pushInstance(L, world, world->root());
            lua_setglobal(L, "game");
            if (auto workspace = world->getService("Workspace")) {
                pushInstance(L, world, *workspace);
                lua_setglobal(L, "workspace");
            }
        }
        lua_unref(L, heartbeatRef);
        const auto taskCode = Luau::compile(taskDispatchSource);
        if (luau_load(L, "=engine-task", taskCode.data(), taskCode.size(), 0) != 0 ||
            lua_pcall(L, 0, 2, 0) != 0) { state.reset(); return; }
        taskAdvance = lua_ref(L, -1);
        lua_pop(L, 1);
        lua_setglobal(L, "task");
        luaL_sandbox(L);
        luaL_sandboxthread(L);
        // Multiple trusted chunks share mutable globals. Import caching would
        // freeze properties such as weld.Active at bytecode load time.
        if(world) lua_setsafeenv(L,LUA_GLOBALSINDEX,false);
        lua_callbacks(L)->userdata = &budget;
        lua_callbacks(L)->interrupt = interrupt;
    }
};
RuntimeSession::RuntimeSession(Config config, DataModel* world) : impl_(std::make_unique<Impl>(config, world)) {}
RuntimeSession::~RuntimeSession() = default;
bool RuntimeSession::close() {
    impl_->threads.clear();
    impl_->state.reset();
    impl_->closed = true;
    return impl_->memory.used == 0;
}
ExecutionResult RuntimeSession::execute(const char* source) {
    auto& p = *impl_;
    ExecutionResult result;
    if (!source || !p.valid) { result.category = "invalid_config"; return result; }
    if (p.closed || p.failed) { result.category = "session_unavailable"; return result; }
    if (!p.state) return result;
    auto& memory = p.memory;
    auto& budget = p.budget;
    budget = Budget{p.config.interrupts, false};
    memory.denied = false;
    auto* L = p.state.get();
    lua_settop(L, 0);
    const auto bytecode = Luau::compile(source);
    int status = luau_load(L, "=trusted-job", bytecode.data(), bytecode.size(), 0);
    const bool loadFailed = status != 0;
    if (!loadFailed) status = lua_pcall(L, 0, 1, 0);
    if (status == 0 && budget.exhausted) status = LUA_ERRRUN;
    const std::string_view category = status == 0 ? "ok" :
        status == LUA_ERRMEM ? (memory.denied ? "memory_quota" : "memory_error") :
        loadFailed ? "load_error" : budget.exhausted ? "execution_budget" : "runtime_error";

    result.category = category;
    result.status = status;
    if (status == 0 && lua_type(L, -1) == LUA_TNUMBER) result.number = lua_tonumber(L, -1);
    result.vmBytes = memory.used;
    result.peakBytes = memory.peak;
    result.remaining = budget.remaining;
    result.accountingOk = memory.peak <= memory.limit && memory.used <= memory.peak;
    lua_settop(L, 0);
    if (status != 0 || !result.accountingOk) p.failed = true;
    return result;
}
ExecutionResult RuntimeSession::emit(double value) {
    auto& p=*impl_;
    ExecutionResult result;
    if (!std::isfinite(value)) { result.category="invalid_event"; return result; }
    if (p.closed || p.failed || !p.state) { result.category="session_unavailable"; return result; }
    p.budget=Budget{p.config.interrupts,false};
    p.memory.denied=false;
    auto* L=p.state.get();
    lua_settop(L,0);
    int status=0;
    if(p.worldOwner) {
        ContactBatch batch{p.worldOwner,p.contactSignals,p.worldOwner->takeRetiredSignals(),p.worldOwner->takeTouchEvents()};
        if(!batch.events.empty() || !batch.retired.empty()) {
            lua_pushcfunction(L,deliverContacts,"deliverContacts");
            lua_pushlightuserdata(L,&batch);
            status=lua_pcall(L,1,0,0);
        }
    }
    if(status==0 && !p.budget.exhausted) {
        lua_getref(L,p.taskAdvance);
        status=lua_pcall(L,0,0,0);
    }
    if(status==0 && !p.budget.exhausted) {
    lua_getref(L,p.nativeFire);
    lua_pushnumber(L,value);
    status=lua_pcall(L,1,0,0);
    }
    if(status==0 && p.budget.exhausted) status=LUA_ERRRUN;
    result.status=status;
    result.category=status==0?"ok":status==LUA_ERRMEM?(p.memory.denied?"memory_quota":"memory_error"):p.budget.exhausted?"execution_budget":"runtime_error";
    result.vmBytes=p.memory.used;
    result.peakBytes=p.memory.peak;
    result.remaining=p.budget.remaining;
    result.accountingOk=p.memory.peak<=p.memory.limit && p.memory.used<=p.memory.peak;
    lua_settop(L,0);
    if(status!=0 || !result.accountingOk) p.failed=true;
    return result;
}
ExecutionResult RuntimeSession::emitPlayer(std::uint64_t id,bool removing) {
    auto& p=*impl_;
    ExecutionResult result;
    if(p.closed || p.failed || !p.state || !p.worldOwner) return result;
    auto node=p.worldOwner->get(id);
    if(!node || node->kind!=DataModel::Kind::player) { result.category="invalid_event"; return result; }
    p.budget=Budget{p.config.interrupts,false};
    p.memory.denied=false;
    auto* L=p.state.get();
    lua_settop(L,0);
    struct Payload { DataModel* world; std::uint64_t id; int ref; };
    Payload payload{p.worldOwner,id,p.playerFire[removing?1:0]};
    lua_pushcfunction(L,(+[](lua_State* L)->int {
        auto* data=static_cast<Payload*>(lua_touserdata(L,1));
        lua_getref(L,data->ref);
        pushInstance(L,data->world,data->id);
        lua_call(L,1,0);
        return 0;
    }),"emitPlayer");
    lua_pushlightuserdata(L,&payload);
    int status=lua_pcall(L,1,0,0);
    if(status==0 && p.budget.exhausted) status=LUA_ERRRUN;
    result.status=status;
    result.category=status==0?"ok":status==LUA_ERRMEM?(p.memory.denied?"memory_quota":"memory_error"):p.budget.exhausted?"execution_budget":"runtime_error";
    result.vmBytes=p.memory.used;
    result.peakBytes=p.memory.peak;
    result.remaining=p.budget.remaining;
    result.accountingOk=p.memory.peak<=p.memory.limit && p.memory.used<=p.memory.peak;
    lua_settop(L,0);
    if(status!=0 || !result.accountingOk) p.failed=true;
    return result;
}
ExecutionResult RuntimeSession::resumeCoroutine(const char* source) {
    return resumeCoroutineById(0,source);
}
ExecutionResult RuntimeSession::resumeCoroutineById(std::uint64_t id,const char* source) {
    auto& p=*impl_;
    ExecutionResult result;
    if(p.closed || p.failed || !p.state) { result.category="session_unavailable"; return result; }
    auto it=p.threads.find(id);
    if(bool(source)==(it!=p.threads.end())) { result.category="invalid_coroutine_state"; return result; }
    if(source && p.threads.size()>=32) { result.category="coroutine_capacity"; return result; }
    if(source) {
        if(p.nextGeneration==0) { result.category="coroutine_capacity"; return result; }
        it=p.threads.try_emplace(id).first;
        it->second.generation=p.nextGeneration++;
    }
    auto& thread=it->second;
    auto* L=p.state.get();
    p.budget=Budget{p.config.interrupts,false};
    p.memory.denied=false;
    lua_settop(L,0);
    int status=0;
    bool loadFailed=false;
    if(source) {
        const auto bytecode=Luau::compile(source);
        // Allocate and root the thread inside a protected call.
        lua_pushcfunction(L, (+[](lua_State* L)->int {
            lua_newthread(L);
            return 1;
        }), "createHostThread");
        status=lua_pcall(L,0,1,0);
        if(status==0) {
            thread.state=lua_tothread(L,-1);
            thread.ref=lua_ref(L,-1);
            lua_pop(L,1);
            status=luau_load(thread.state,"=host-coroutine",bytecode.data(),bytecode.size(),0);
            loadFailed=status!=0;
        }
    }
    if(status==0) status=lua_resume(thread.state,L,0);
    if(p.budget.exhausted && (status==0 || status==LUA_YIELD)) status=LUA_ERRRUN;
    result.status=status;
    result.category=status==0?"ok":status==LUA_YIELD?"yielded":status==LUA_ERRMEM?(p.memory.denied?"memory_quota":"memory_error"):loadFailed?"load_error":p.budget.exhausted?"execution_budget":"runtime_error";
    if(thread.state && (status==0 || status==LUA_YIELD) && lua_gettop(thread.state)>0 && lua_type(thread.state,-1)==LUA_TNUMBER)
        result.number=lua_tonumber(thread.state,-1);
    if(thread.state) {
        lua_settop(thread.state,0);
        if(status!=LUA_YIELD) {
            lua_unref(L,thread.ref);
            thread.state=nullptr;
            thread.ref=-1;
        }
    }
    if(status!=LUA_YIELD) p.threads.erase(it);
    result.vmBytes=p.memory.used;
    result.peakBytes=p.memory.peak;
    result.remaining=p.budget.remaining;
    result.accountingOk=p.memory.peak<=p.memory.limit && p.memory.used<=p.memory.peak;
    if((status!=0 && status!=LUA_YIELD)||!result.accountingOk) p.failed=true;
    return result;
}
std::optional<std::uint64_t> RuntimeSession::coroutineGeneration(std::uint64_t id) const {
    const auto& p=*impl_;
    if(p.closed || p.failed || !p.state) return {};
    auto it=p.threads.find(id);
    if(it==p.threads.end()) return {};
    return it->second.generation;
}
ExecutionResult executeTrusted(const char* source, Config config) {
    RuntimeSession session(config);
    auto result = session.execute(source);
    result.accountingOk = session.close() && result.accountingOk;
    return result;
}
}
