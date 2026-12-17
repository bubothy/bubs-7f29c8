// Included inside runtime.cpp's private bridge namespace.
std::string_view checkedName(lua_State* L,int index) {
    luaL_checktype(L,index,LUA_TSTRING);
    size_t n;
    auto s=lua_tolstring(L,index,&n);
    return {s,n};
}

struct QueryParams {
    DataModel* world;
    DataModel::Id roots[256]{};
    int count=0, maxParts=0;
    bool include=false, respect=false, ignoreWater=false;
    char group[101]="Default";
};
constexpr auto rayType="rcc.RaycastParams";
constexpr auto overlapType="rcc.OverlapParams";
QueryParams* params(lua_State* L,int i,const char* type) {
    return static_cast<QueryParams*>(luaL_checkudata(L,i,type));
}
int paramsNew(lua_State* L) {
    auto world=static_cast<DataModel*>(lua_touserdata(L,lua_upvalueindex(1)));
    pushValue(L,QueryParams{world},lua_tostring(L,lua_upvalueindex(2)));
    return 1;
}
int paramsIndex(lua_State* L) {
    bool overlap=hasType(L,1,overlapType);
    auto p=params(L,1,overlap?overlapType:rayType);
    auto key=checkedName(L,2);
    if(key=="FilterDescendantsInstances") {
        lua_createtable(L,p->count,0);
        for(int i=0;i<p->count;++i) {
            pushInstance(L,p->world,p->roots[i]);
            lua_rawseti(L,-2,i+1);
        }
    } else if(key=="FilterType") lua_pushstring(L,p->include?"Include":"Exclude");
    else if(key=="CollisionGroup") lua_pushstring(L,p->group);
    else if(key=="RespectCanCollide") lua_pushboolean(L,p->respect);
    else if(!overlap && key=="IgnoreWater") lua_pushboolean(L,p->ignoreWater);
    else if(overlap && key=="MaxParts") lua_pushinteger(L,p->maxParts);
    else luaL_error(L,"unknown query property");
    return 1;
}
int paramsWrite(lua_State* L) {
    bool overlap=hasType(L,1,overlapType);
    auto p=params(L,1,overlap?overlapType:rayType);
    auto key=checkedName(L,2);
    if(key=="FilterDescendantsInstances") {
        luaL_checktype(L,3,LUA_TTABLE);
        DataModel::Id ids[256];
        int count=0;
        lua_pushnil(L);
        while(lua_next(L,3)) {
            if(count>=256 || lua_type(L,-2)!=LUA_TNUMBER || lua_tonumber(L,-2)!=count+1)
                luaL_error(L,"expected dense array of at most 256 instances");
            auto h=liveHandle(L,-1);
            if(h->world!=p->world) luaL_error(L,"foreign instance");
            ids[count++]=h->id;
            lua_pop(L,1);
        }
        std::copy_n(ids,count,p->roots);
        p->count=count;
    } else if(key=="FilterType") {
        auto v=checkedName(L,3);
        if(v!="Include" && v!="Exclude") luaL_error(L,"invalid filter type");
        p->include=v=="Include";
    } else if(key=="CollisionGroup") {
        auto v=checkedName(L,3);
        if(!p->world->collisionGroupId(v)) luaL_error(L,"unknown group");
        std::copy(v.begin(),v.end(),p->group);
        p->group[v.size()]=0;
    } else if(key=="RespectCanCollide" || (!overlap && key=="IgnoreWater")) {
        luaL_checktype(L,3,LUA_TBOOLEAN);
        (key=="IgnoreWater"?p->ignoreWater:p->respect)=lua_toboolean(L,3);
    } else if(overlap && key=="MaxParts") {
        double v=number(L,3);
        if(v<0 || v>2147483647 || v!=std::floor(v)) luaL_error(L,"invalid MaxParts");
        p->maxParts=static_cast<int>(v);
    } else luaL_error(L,"unknown query property");
    return 0;
}

constexpr auto materialType="rcc.PhysicalProperties";
int materialNew(lua_State* L) {
    if(lua_gettop(L)!=3) luaL_error(L,"expected density, friction, elasticity");
    DataModel::PhysicalMaterial m{number(L,1),number(L,2),number(L,3)};
    if(m.density<.01 || m.density>100000 || m.friction<0 || m.friction>2 ||
       m.restitution<0 || m.restitution>1) luaL_error(L,"invalid physical properties");
    pushValue(L,m,materialType);
    return 1;
}
int materialIndex(lua_State* L) {
    auto m=value<DataModel::PhysicalMaterial>(L,1,materialType);
    auto key=checkedName(L,2);
    if(key=="Density") lua_pushnumber(L,m.density);
    else if(key=="Friction") lua_pushnumber(L,m.friction);
    else if(key=="Elasticity") lua_pushnumber(L,m.restitution);
    else luaL_error(L,"unsupported physical property");
    return 1;
}
void installQueries(lua_State* L,DataModel* world) {
    luaL_newmetatable(L,materialType);
    lua_pushstring(L,"PhysicalProperties"); lua_setfield(L,-2,"__metatable");
    lua_pushcfunction(L,materialIndex,"materialIndex"); lua_setfield(L,-2,"__index");
    lua_setreadonly(L,-1,true);
    lua_pop(L,1);
    lua_newtable(L);
    lua_pushcfunction(L,materialNew,"materialNew"); lua_setfield(L,-2,"new");
    lua_setreadonly(L,-1,true);
    lua_setglobal(L,"PhysicalProperties");
    frames::install(L);
    for(auto name:{"RaycastParams","OverlapParams"}) {
        auto type=std::string_view(name)=="OverlapParams"?overlapType:rayType;
        luaL_newmetatable(L,type);
        lua_pushstring(L,name); lua_setfield(L,-2,"__metatable");
        lua_pushcfunction(L,paramsIndex,"queryRead"); lua_setfield(L,-2,"__index");
        lua_pushcfunction(L,paramsWrite,"queryWrite"); lua_setfield(L,-2,"__newindex");
        lua_setreadonly(L,-1,true);
        lua_pop(L,1);
        lua_newtable(L);
        lua_pushlightuserdata(L,world);
        lua_pushstring(L,type);
        lua_pushcclosure(L,paramsNew,"paramsNew",2);
        lua_setfield(L,-2,"new");
        lua_setreadonly(L,-1,true);
        lua_setglobal(L,name);
    }
    lua_newtable(L);
    lua_newtable(L);
    for(auto name:{"Include","Exclude"}) { lua_pushstring(L,name); lua_setfield(L,-2,name); }
    lua_setreadonly(L,-1,true);
    lua_setfield(L,-2,"RaycastFilterType");
    installMechanismEnums(L);
    lua_setreadonly(L,-1,true);
    lua_setglobal(L,"Enum");
}

enum class Shape { Ray, Sphere, Box };
template<Shape shape,bool overlap>
int queryWorkspace(lua_State* L,InstanceHandle* h) {
    constexpr bool box=shape==Shape::Box;
    constexpr int index=overlap?4:shape==Shape::Ray?4:5;
    Frame frame;
    if constexpr(box) frame=value<Frame>(L,2,"rcc.CFrame");
    else frame.p=value<V>(L,2,"rcc.Vector3");
    V origin=frame.p,half{},direction{};
    double radius=0;
    if constexpr(box) {
        auto size=value<V>(L,3,"rcc.Vector3");
        if(size.x<=0 || size.y<=0 || size.z<=0 || std::max({size.x,size.y,size.z})>1e6)
            luaL_error(L,"invalid box size");
        half={size.x/2,size.y/2,size.z/2};
    }
    if constexpr(shape==Shape::Sphere) {
        radius=number(L,3);
        if(radius<=0 || radius>1e6) luaL_error(L,"invalid radius");
    }
    if constexpr(!overlap) direction=value<V>(L,index-1,"rcc.Vector3");
    if(std::max({std::abs(origin.x),std::abs(origin.y),std::abs(origin.z),
                 std::abs(direction.x),std::abs(direction.y),std::abs(direction.z)})>1e9)
        luaL_error(L,"query outside supported range");
    auto& world=*h->world;
    QueryParams defaults{&world};
    auto p=lua_isnoneornil(L,index)?&defaults:params(L,index,overlap?overlapType:rayType);
    auto group=world.collisionGroupId(p->group);
    if(!group || p->world!=&world) luaL_error(L,"invalid query parameters");
    std::optional<SpatialHit> best;
    DataModel::Id closest{};
    int count=0;
    if constexpr(overlap) lua_newtable(L);
    for(auto id:world.descendants(h->id)) {
        auto node=world.get(id);
        if(!node || node->kind!=DataModel::Kind::part) continue;
        auto& part=node->part;
        if(!part.canCollide && (p->respect || !part.canQuery)) continue;
        if(!world.collisionAllowed(*group,*world.collisionGroupId(part.collisionGroup))) continue;
        bool matched=std::any_of(p->roots,p->roots+p->count,[&](auto root){
            return id==root || world.isDescendantOf(id,root);
        });
        if(matched!=p->include) continue;
        if constexpr(overlap) {
            if(!overlapsPart(part,origin,radius,half,frame)) continue;
            pushInstance(L,&world,id);
            lua_rawseti(L,-2,++count);
            if(count==p->maxParts) break;
        } else {
            auto hit=castPart(part,origin,direction,radius,half,frame);
            if(hit && (!best || hit->distance<best->distance)) { best=hit; closest=id; }
        }
    }
    if constexpr(overlap) return 1;
    if(!best) { lua_pushnil(L); return 1; }
    lua_createtable(L,0,4);
    pushInstance(L,&world,closest); lua_setfield(L,-2,"Instance");
    pushVector(L,best->position); lua_setfield(L,-2,"Position");
    pushVector(L,best->normal); lua_setfield(L,-2,"Normal");
    lua_pushnumber(L,best->distance); lua_setfield(L,-2,"Distance");
    lua_setreadonly(L,-1,true);
    return 1;
}

// One list generates receiver-checked entry points and the lookup table.
#define PHYSICS_API(X) \
    X(PhysicsService, RegisterCollisionGroup, registerGroup(L,h)) \
    X(PhysicsService, RenameCollisionGroup, renameGroup(L,h)) \
    X(PhysicsService, UnregisterCollisionGroup, unregisterGroup(L,h)) \
    X(PhysicsService, IsCollisionGroupRegistered, registeredGroup(L,h)) \
    X(PhysicsService, GetRegisteredCollisionGroups, listGroups(L,h)) \
    X(PhysicsService, CollisionGroupSetCollidable, setRule(L,h)) \
    X(PhysicsService, CollisionGroupsAreCollidable, readRule(L,h)) \
    X(Attachment, GetConstraints, attachedConstraints(L,h)) \
    X(Part, GetConnectedParts, connectedParts(L,h)) \
    X(Part, GetRootPart, rootPart(L,h)) \
    X(Part, GetVelocityAtPosition, pointVelocity(L,h)) \
    X(Part, GetMass, partMass(L,h)) \
    X(Part, ApplyAngularImpulse, angularImpulse(L,h)) \
    X(Part, ApplyImpulseAtPosition, offsetImpulse(L,h)) \
    X(Part, ApplyImpulse, impulse(L,h)) \
    X(Workspace, Raycast, (queryWorkspace<Shape::Ray,false>(L,h))) \
    X(Workspace, Spherecast, (queryWorkspace<Shape::Sphere,false>(L,h))) \
    X(Workspace, Blockcast, (queryWorkspace<Shape::Box,false>(L,h))) \
    X(Workspace, GetPartBoundsInRadius, (queryWorkspace<Shape::Sphere,true>(L,h))) \
    X(Workspace, GetPartBoundsInBox, (queryWorkspace<Shape::Box,true>(L,h)))

int registerGroup(lua_State* L,InstanceHandle* h) {
    if(!h->world->registerCollisionGroup(checkedName(L,2))) luaL_error(L,"group registration rejected");
    return 0;
}
int renameGroup(lua_State* L,InstanceHandle* h) {
    if(!h->world->renameCollisionGroup(checkedName(L,2),checkedName(L,3))) luaL_error(L,"group rename rejected");
    return 0;
}
int unregisterGroup(lua_State* L,InstanceHandle* h) {
    if(!h->world->unregisterCollisionGroup(checkedName(L,2))) luaL_error(L,"group removal rejected");
    return 0;
}
int registeredGroup(lua_State* L,InstanceHandle* h) {
    lua_pushboolean(L,h->world->collisionGroupId(checkedName(L,2)).has_value());
    return 1;
}
int listGroups(lua_State* L,InstanceHandle* h) {
    lua_newtable(L);
    int index=1;
    // Keep existing ID order while emitting a dense Lua array.
    const std::string* byId[32]{};
    for(const auto& [name,id]:h->world->collisionGroups()) byId[id]=&name;
    for(const auto* name:byId) {
        if(!name) continue;
        lua_newtable(L);
        lua_pushstring(L,name->c_str()); lua_setfield(L,-2,"name");
        lua_rawseti(L,-2,index++);
    }
    return 1;
}
int setRule(lua_State* L,InstanceHandle* h) {
    luaL_checktype(L,4,LUA_TBOOLEAN);
    if(!h->world->configureCollision(checkedName(L,2),checkedName(L,3),lua_toboolean(L,4)))
        luaL_error(L,"unknown collision group");
    return 0;
}
int readRule(lua_State* L,InstanceHandle* h) {
    auto a=h->world->collisionGroupId(checkedName(L,2)), b=h->world->collisionGroupId(checkedName(L,3));
    lua_pushboolean(L,!a || !b || h->world->collisionAllowed(*a,*b));
    return 1;
}
int attachedConstraints(lua_State* L,InstanceHandle* h) {
    lua_newtable(L);
    int count=0;
    for(auto id:h->world->descendants(h->world->root())) {
        auto n=h->world->get(id);
        if(n->kind==DataModel::Kind::mechanism && (n->part0==h->id || n->part1==h->id)) {
            pushInstance(L,h->world,id);
            lua_rawseti(L,-2,++count);
        }
    }
    return 1;
}
int connectedParts(lua_State* L,InstanceHandle* h) {
    if(!lua_isnoneornil(L,2)) luaL_checktype(L,2,LUA_TBOOLEAN);
    auto ids=h->world->topology().connected(h->id,lua_toboolean(L,2));
    lua_createtable(L,static_cast<int>(ids.size()-1),0);
    for(int i=1;i<static_cast<int>(ids.size());++i) {
        pushInstance(L,h->world,ids[i]);
        lua_rawseti(L,-2,i);
    }
    return 1;
}
int rootPart(lua_State* L,InstanceHandle* h) {
    pushInstance(L,h->world,h->world->assembly(h->id).root);
    return 1;
}
int partMass(lua_State* L,InstanceHandle* h) {
    lua_pushnumber(L,DataModel::mass(h->world->get(h->id)->part));
    return 1;
}
// Write the rigid velocity field atomically, preserving the other component.
bool setAssemblyVelocity(InstanceHandle* h,std::string_view key,V value) {
    auto& world=*h->world;
    if(world.get(h->id)->kind!=DataModel::Kind::part) return false;
    auto bounded=[](V v) {return std::abs(v.x)<=10000 && std::abs(v.y)<=10000 && std::abs(v.z)<=10000;};
    if(!bounded(value)) return false;
    auto a=world.assembly(h->id);
    if(key=="AssemblyAngularVelocity") a.spin=value;
    else a.velocity=value;
    std::vector<std::pair<DataModel::Id,V>> updates;
    for(auto member:world.topology().connected(h->id)) {
        auto offset=spatial::sub(world.get(member)->part.position,a.center);
        auto linear=spatial::add(a.velocity,spatial::cross(a.spin,offset));
        if(!bounded(linear)) return false;
        updates.emplace_back(member,linear);
    }
    for(auto [id,v]:updates) {
        world.setProperty(id,"AssemblyLinearVelocity",v);
        world.setProperty(id,"AssemblyAngularVelocity",a.spin);
    }
    return true;
}
int pointVelocity(lua_State* L,InstanceHandle* h) {
    auto point=value<V>(L,2,"rcc.Vector3");
    auto a=h->world->assembly(h->id);
    pushVector(L,spatial::add(a.velocity,spatial::cross(a.spin,spatial::sub(point,a.center))));
    return 1;
}
int angularImpulse(lua_State* L,InstanceHandle* h) {
    if(!h->world->applyImpulse(h->id,{},value<V>(L,2,"rcc.Vector3"))) luaL_error(L,"invalid angular impulse");
    return 0;
}
int offsetImpulse(lua_State* L,InstanceHandle* h) {
    auto impulse=value<V>(L,2,"rcc.Vector3"), point=value<V>(L,3,"rcc.Vector3");
    auto offset=spatial::sub(point,h->world->assembly(h->id).center);
    if(!h->world->applyImpulse(h->id,impulse,spatial::cross(offset,impulse))) luaL_error(L,"invalid offset impulse");
    return 0;
}
int impulse(lua_State* L,InstanceHandle* h) {
    if(!h->world->applyImpulse(h->id,value<V>(L,2,"rcc.Vector3"))) luaL_error(L,"invalid impulse");
    return 0;
}
bool matchesReceiver(InstanceHandle* h,std::string_view owner) {
    auto n=h->world->get(h->id);
    if(owner=="Attachment") return n && n->kind==DataModel::Kind::attachment;
    return n && (owner=="Part"?n->kind==DataModel::Kind::part:
        n->kind==DataModel::Kind::service && n->name==owner);
}
#define ENTRY(owner,name,call) static int bind##name(lua_State* L) { \
    auto h=liveHandle(L,1); \
    if(!matchesReceiver(h,#owner)) luaL_error(L,"expected " #owner); \
    return call; \
}
PHYSICS_API(ENTRY)
#undef ENTRY
bool physicsMethod(lua_State* L,InstanceHandle* h,std::string_view key) {
    struct Binding { const char* owner; const char* name; lua_CFunction fn; };
#define ROW(owner,name,call) {#owner,#name,bind##name},
    static constexpr Binding bindings[]={ PHYSICS_API(ROW) };
#undef ROW
#undef PHYSICS_API
    for(auto& binding:bindings) {
        if(key==binding.name && matchesReceiver(h,binding.owner)) {
            lua_pushcfunction(L,binding.fn,binding.name);
            return true;
        }
    }
    return false;
}
