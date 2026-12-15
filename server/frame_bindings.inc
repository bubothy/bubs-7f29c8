// Rigid transforms only. Reject singular or non-orthogonal matrices before
// transpose-based inversion or use as a spatial separating axis.
constexpr auto frameType="rcc.CFrame";
void pushFrame(lua_State* L,Frame f) {
    using spatial::dot;
    auto unit=[](V v){return std::abs(spatial::dot(v,v)-1)<1e-6;};
    if(!std::isfinite(f.p.x)||!std::isfinite(f.p.y)||!std::isfinite(f.p.z)||
       !unit(f.x)||!unit(f.y)||!unit(f.z)||std::abs(dot(f.x,f.y))>1e-6||
       std::abs(dot(f.y,f.z))>1e-6||std::abs(dot(f.x,f.z))>1e-6||
       dot(spatial::cross(f.x,f.y),f.z)<0)
        luaL_error(L,"invalid rigid transform");
    pushValue(L,f,frameType);
}

namespace frames {
using namespace spatial;
Frame read(lua_State* L,int i=1) {return value<Frame>(L,i,frameType);}
V vec(lua_State* L,int i) {return value<V>(L,i,"rcc.Vector3");}
V normalized(lua_State* L,V a) {
    double m=std::hypot(a.x,a.y,a.z);
    if(!std::isfinite(m)||m==0) luaL_error(L,"invalid direction");
    return {a.x/m,a.y/m,a.z/m};
}
Frame axisAngle(V axis,double t) {
    double c=std::cos(t),s=std::sin(t);
    auto rotate=[&](V v){return add(add(mul(v,c),mul(cross(axis,v),s)),mul(axis,dot(axis,v)*(1-c)));};
    return {{},rotate(axes[0]),rotate(axes[1]),rotate(axes[2])};
}
// R - R^T vanishes at pi. Recover the axis from the longest column of
// R + R^T - 2 cos(theta) I there, retaining the sign from the skew part.
double angleOf(Frame f,V& axis) {
    V skew{f.y.z-f.z.y,f.z.x-f.x.z,f.x.y-f.y.x};
    double c=(f.x.x+f.y.y+f.z.z-1)/2,s=std::hypot(skew.x,skew.y,skew.z)/2;
    if(c<-.99) {
        auto t=f.inverse();
        V best{};
        for(auto a:axes) {
            auto col=sub(add(f.rotate(a),t.rotate(a)),mul(a,2*c));
            if(dot(col,col)>dot(best,best)) best=col;
        }
        axis=mul(best,(dot(skew,best)<0?-1:1)/std::sqrt(dot(best,best)));
    } else axis=s<1e-15?axes[0]:mul(skew,.5/s);
    return std::atan2(s,c);
}
template<bool along> int look(lua_State* L) {
    V p=vec(L,1),v=vec(L,2),up=lua_isnoneornil(L,3)?axes[1]:normalized(L,vec(L,3));
    V z=normalized(L,along?mul(v,-1):sub(p,v)),x=cross(up,z);
    if(dot(x,x)<1e-20) x=cross(std::abs(z.y)<.9?axes[1]:axes[2],z);
    x=normalized(L,x);
    pushFrame(L,{p,x,cross(z,x),z});
    return 1;
}
int make(lua_State* L) {
    int n=lua_gettop(L);
    Frame f;
    if(n==2) return look<false>(L);
    if(n==1) f.p=vec(L,1);
    else if(n==3||n==7||n==12) {
        if(n==7) {
            V q{number(L,4),number(L,5),number(L,6)};
            double w=number(L,7),m=std::hypot(q.x,q.y,q.z);
            if(m!=0) f=axisAngle(normalized(L,q),2*std::atan2(m,w));
            else if(w==0) luaL_error(L,"zero quaternion");
        } else if(n==12) {
            f.x={number(L,4),number(L,7),number(L,10)};
            f.y={number(L,5),number(L,8),number(L,11)};
            f.z={number(L,6),number(L,9),number(L,12)};
        }
        f.p={number(L,1),number(L,2),number(L,3)};
    } else if(n!=0) luaL_error(L,"invalid CFrame constructor");
    pushFrame(L,f);
    return 1;
}
int matrix(lua_State* L) {
    V p=vec(L,1),x=vec(L,2),y=vec(L,3);
    pushFrame(L,{p,x,y,lua_isnoneornil(L,4)?normalized(L,cross(x,y)):vec(L,4)});
    return 1;
}
int axis(lua_State* L) {
    pushFrame(L,axisAngle(normalized(L,vec(L,1)),number(L,2)));
    return 1;
}
template<bool yxz> int angles(lua_State* L) {
    auto x=Frame::rx(number(L,1)),y=Frame::ry(number(L,2)),z=Frame::rz(number(L,3));
    pushFrame(L,(yxz?y*x:x*y)*z);
    return 1;
}
template<bool yxz> int componentsEuler(lua_State* L) {
    auto f=read(L);
    double c=std::hypot(yxz?f.x.y:f.x.x,yxz?f.y.y:f.y.x);
    double x,y,z;
    if constexpr(yxz) {
        x=std::atan2(-f.z.y,c);
        y=c<1e-12?std::atan2(-f.x.z,f.x.x):std::atan2(f.z.x,f.z.z);
        z=c<1e-12?0:std::atan2(f.x.y,f.y.y);
    } else {
        x=c<1e-12?std::atan2(f.y.z,f.y.y):std::atan2(-f.z.y,f.z.z);
        y=std::atan2(f.z.x,c);
        z=c<1e-12?0:std::atan2(-f.y.x,f.x.x);
    }
    for(double t:{x,y,z}) lua_pushnumber(L,t);
    return 3;
}
// Reorder the coordinate basis to XYZ. Odd permutations reverse the sign
// of axial angles. At gimbal lock choose the last angle to be zero.
std::string_view rotationOrder(lua_State* L,int i) {
    if(lua_isnoneornil(L,i)) return "XYZ";
    size_t n;
    const char* s=luaL_checklstring(L,i,&n);
    std::string_view order(s,n);
    for(auto valid:{"XYZ","XZY","YXZ","YZX","ZXY","ZYX"}) if(order==valid) return order;
    luaL_error(L,"invalid rotation order");
    return {};
}
int orderedEuler(lua_State* L) {
    Frame rotations[]={Frame::rx(number(L,1)),Frame::ry(number(L,2)),Frame::rz(number(L,3))};
    Frame result;
    for(char c:rotationOrder(L,4)) result=result*rotations[c-'X'];
    pushFrame(L,result);
    return 1;
}
int extractEuler(lua_State* L) {
    auto order=rotationOrder(L,2);
    auto f=read(L);
    int i=order[0]-'X', j=order[1]-'X', k=order[2]-'X';
    double sign=(i+1)%3==j?1:-1;
    auto m=[&](int row,int col){return dot(axes[row],f.rotate(axes[col]));};
    double c=std::hypot(m(i,i),m(i,j)),v[3]{};
    v[i]=sign*(c<1e-12?std::atan2(m(k,j),m(j,j)):std::atan2(-m(j,k),m(k,k)));
    v[j]=sign*std::atan2(m(i,k),c);
    v[k]=c<1e-12?0:sign*std::atan2(-m(i,j),m(i,i));
    for(double t:v) lua_pushnumber(L,t);
    return 3;
}
int between(lua_State* L) {
    auto a=normalized(L,vec(L,1)),b=normalized(L,vec(L,2));
    auto axis=cross(a,b);
    double s=std::hypot(axis.x,axis.y,axis.z);
    if(s<1e-15) axis=cross(a,std::abs(a.x)<0.9?axes[0]:axes[1]);
    pushFrame(L,axisAngle(normalized(L,axis),std::atan2(s,dot(a,b))));
    return 1;
}
int orthonormalize(lua_State* L) {
    auto f=read(L);
    f.x=normalized(L,f.x);
    f.z=normalized(L,cross(f.x,f.y));
    f.y=cross(f.z,f.x);
    pushFrame(L,f);
    return 1;
}
int fuzzy(lua_State* L) {
    auto a=read(L),b=read(L,2);
    double eps=lua_isnoneornil(L,3)?1e-5:number(L,3);
    auto near=[&](V x,V y) {
        auto d=sub(x,y);
        return std::max({std::abs(d.x),std::abs(d.y),std::abs(d.z)})<=eps;
    };
    lua_pushboolean(L,near(a.p,b.p)&&near(a.x,b.x)&&near(a.y,b.y)&&near(a.z,b.z));
    return 1;
}
int angleBetween(lua_State* L) {
    V axis;
    lua_pushnumber(L,angleOf(read(L).inverse()*read(L,2),axis));
    return 1;
}
int components(lua_State* L) {
    auto f=read(L);
    for(double t:{f.p.x,f.p.y,f.p.z,f.x.x,f.y.x,f.z.x,f.x.y,f.y.y,f.z.y,f.x.z,f.y.z,f.z.z})
        lua_pushnumber(L,t);
    return 12;
}
int toAxis(lua_State* L) {
    V a;
    double t=angleOf(read(L),a);
    pushVector(L,a);
    lua_pushnumber(L,t);
    return 2;
}
int interpolate(lua_State* L) {
    Frame f=read(L),g=read(L,2);
    double alpha=number(L,3);
    V a;
    double t=angleOf(f.inverse()*g,a);
    Frame out=f*axisAngle(a,t*alpha);
    out.p=add(mul(f.p,1-alpha),mul(g.p,alpha));
    pushFrame(L,out);
    return 1;
}
int inverse(lua_State* L) {pushFrame(L,read(L).inverse()); return 1;}
int equal(lua_State* L) {lua_pushboolean(L,read(L)==read(L,2)); return 1;}
int product(lua_State* L) {
    auto f=read(L);
    if(hasType(L,2,frameType)) pushFrame(L,f*read(L,2));
    else pushVector(L,f.point(vec(L,2)));
    return 1;
}
template<int sign> int shift(lua_State* L) {
    auto f=read(L);
    f.p=add(f.p,mul(vec(L,2),sign));
    pushFrame(L,f);
    return 1;
}
enum class Input { Transform,Point,Vector };
template<bool local,Input kind> int transform(lua_State* L) {
    auto f=read(L);
    if constexpr(local) f=f.inverse();
    int n=lua_gettop(L);
    luaL_checkstack(L,n,"too many transforms");
    for(int i=2;i<=n;++i) {
        if constexpr(kind==Input::Transform) pushFrame(L,f*read(L,i));
        else if constexpr(kind==Input::Point) pushVector(L,f.point(vec(L,i)));
        else pushVector(L,f.rotate(vec(L,i)));
    }
    return n-1;
}
struct Entry {const char* name;lua_CFunction fn;};
int index(lua_State* L) {
    auto f=read(L);
    size_t n;
    auto s=luaL_checklstring(L,2,&n);
    std::string_view k(s,n);
    if(k=="Position"||k=="p") pushVector(L,f.p);
    else if(k=="X") lua_pushnumber(L,f.p.x);
    else if(k=="Y") lua_pushnumber(L,f.p.y);
    else if(k=="Z") lua_pushnumber(L,f.p.z);
    else if(k=="Rotation") {f.p={}; pushFrame(L,f);}
    else if(k=="RightVector"||k=="XVector") pushVector(L,f.x);
    else if(k=="UpVector"||k=="YVector") pushVector(L,f.y);
    else if(k=="ZVector") pushVector(L,f.z);
    else if(k=="LookVector") pushVector(L,mul(f.z,-1));
    else {
        static constexpr Entry methods[]={
            {"ToEulerAngles",extractEuler},{"Orthonormalize",orthonormalize},
            {"FuzzyEq",fuzzy},{"AngleBetween",angleBetween},{"Inverse",inverse},{"Lerp",interpolate},{"GetComponents",components},
            {"ToAxisAngle",toAxis},{"ToEulerAnglesXYZ",componentsEuler<false>},
            {"ToOrientation",componentsEuler<true>},{"ToEulerAnglesYXZ",componentsEuler<true>},
            {"ToWorldSpace",transform<false,Input::Transform>},{"ToObjectSpace",transform<true,Input::Transform>},
            {"PointToWorldSpace",transform<false,Input::Point>},{"PointToObjectSpace",transform<true,Input::Point>},
            {"VectorToWorldSpace",transform<false,Input::Vector>},{"VectorToObjectSpace",transform<true,Input::Vector>}
        };
        for(auto m:methods) if(k==m.name) {lua_pushcfunction(L,m.fn,m.name); return 1;}
        luaL_error(L,"unknown CFrame member");
    }
    return 1;
}
void install(lua_State* L) {
    static constexpr Entry meta[]={{"__index",index},{"__eq",equal},{"__mul",product},
                                   {"__add",shift<1>},{"__sub",shift<-1>}};
    static constexpr Entry constructors[]={
        {"fromEulerAngles",orderedEuler},{"fromRotationBetweenVectors",between},
        {"new",make},{"Angles",angles<false>},{"fromEulerAnglesXYZ",angles<false>},
        {"fromEulerAnglesYXZ",angles<true>},{"fromOrientation",angles<true>},
        {"lookAt",look<false>},{"lookAlong",look<true>},{"fromMatrix",matrix},{"fromAxisAngle",axis}
    };
    luaL_newmetatable(L,frameType);
    lua_pushstring(L,"CFrame"); lua_setfield(L,-2,"__metatable");
    for(auto m:meta) {lua_pushcfunction(L,m.fn,m.name); lua_setfield(L,-2,m.name);}
    lua_setreadonly(L,-1,true);
    lua_pop(L,1);
    lua_newtable(L);
    pushFrame(L,{}); lua_setfield(L,-2,"identity");
    for(auto m:constructors) {lua_pushcfunction(L,m.fn,m.name); lua_setfield(L,-2,m.name);}
    lua_setreadonly(L,-1,true);
    lua_setglobal(L,"CFrame");
}
}
