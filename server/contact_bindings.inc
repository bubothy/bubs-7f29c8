// Each world VM owns its private signal table. The public object exposes
// Connect only. Contact callbacks run after writeback, outside Jolt locks.
void touchKey(lua_State* L,DataModel::Id id,bool ended) {
    char key[sizeof(id)+1];
    std::memcpy(key,&id,sizeof(id));
    key[sizeof(id)]=static_cast<char>(ended);
    lua_pushlstring(L,key,sizeof(key));
}
int touchSignal(lua_State* L,InstanceHandle* h,bool ended) {
    h->world->observeTouches(h->id);
    lua_pushvalue(L,lua_upvalueindex(4));
    int table=lua_gettop(L);
    touchKey(L,h->id,ended);
    lua_rawget(L,table);
    if(lua_isnil(L,-1)) {
        lua_pop(L,1);
        lua_createtable(L,3,0);
        int signal=lua_gettop(L);
        lua_pushvalue(L,lua_upvalueindex(5));
        lua_call(L,0,3);
        for(int i=3;i>=1;--i) lua_rawseti(L,signal,i);
        touchKey(L,h->id,ended);
        lua_pushvalue(L,signal);
        lua_rawset(L,table);
    }
    lua_rawgeti(L,-1,1);
    return 1;
}
struct ContactBatch {
    DataModel* world;
    int signals;
    std::set<DataModel::Id> retired;
    std::vector<DataModel::TouchEvent> events;
};
int deliverContacts(lua_State* L) {
    auto& batch=*static_cast<ContactBatch*>(lua_touserdata(L,1));
    lua_getref(L,batch.signals);
    int table=lua_gettop(L);
    for(auto id:batch.retired) for(bool ended:{false,true}) {
        touchKey(L,id,ended);
        lua_rawget(L,table);
        if(!lua_isnil(L,-1)) {
            lua_rawgeti(L,-1,3);
            lua_call(L,0,0);
            touchKey(L,id,ended);
            lua_pushnil(L);
            lua_rawset(L,table);
        }
        lua_pop(L,1);
    }
    for(auto [receiver,other,ended]:batch.events) {
        if(!batch.world->get(receiver) || !batch.world->get(other)) continue;
        touchKey(L,receiver,ended);
        lua_rawget(L,table);
        if(!lua_isnil(L,-1)) {
            lua_rawgeti(L,-1,2);
            pushInstance(L,batch.world,other);
            lua_call(L,1,0);
        }
        lua_pop(L,1);
    }
    return 0;
}
int touchingParts(lua_State* L) {
    auto h=liveHandle(L,1);
    if(!matchesReceiver(h,"Part")) luaL_error(L,"expected Part");
    lua_newtable(L);
    int i=0;
    for(auto id:h->world->touching(h->id)) {
        pushInstance(L,h->world,id);
        lua_rawseti(L,-2,++i);
    }
    return 1;
}
int wakePart(lua_State* L) {
    auto h=liveHandle(L,1);
    if(!h->world->wakePart(h->id)) luaL_error(L,"expected Part");
    return 0;
}
