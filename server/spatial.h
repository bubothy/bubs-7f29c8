#pragma once
#include "datamodel.h"
#include <algorithm>
#include <array>
#include <numbers>

namespace rcc {
struct SpatialHit {
    double distance;
    DataModel::Vector3 position, normal;
};

namespace spatial {
using V = DataModel::Vector3;
inline V add(V a,V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V mul(V a,double t) { return {a.x*t,a.y*t,a.z*t}; }
inline V sub(V a,V b) { return add(a,mul(b,-1)); }
inline double dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline constexpr V axes[3]={{1,0,0},{0,1,0},{0,0,1}};

struct Box {
    V center,half;
    V basis[3]={{1,0,0},{0,1,0},{0,0,1}};
    Box(V c,V h):center(c),half(h) {}
    explicit Box(const DataModel::PartProperties& p):Box(p.position,mul(p.size,0.5)) {
        // Match the simulation bridge's Rz * Ry * Rx Euler rotation.
        V angle=mul(p.orientation,std::numbers::pi/180);
        for(V axis:axes) {
            double t=dot(axis,angle);
            if(t==0) continue;
            double c=std::cos(t),s=std::sin(t);
            for(V& b:basis)
                b=add(add(mul(b,c),mul(cross(axis,b),s)),mul(axis,dot(axis,b)*(1-c)));
        }
    }
    double extent(V axis) const {
        double result=0;
        for(int i=0;i<3;++i) result+=std::abs(dot(basis[i],axis))*dot(half,axes[i]);
        return result;
    }
    V closest(V point) const {
        V result=center;
        for(int i=0;i<3;++i) {
            double h=dot(half,axes[i]);
            result=add(result,mul(basis[i],std::clamp(dot(sub(point,center),basis[i]),-h,h)));
        }
        return result;
    }
};

// Intersect the time intervals of projected overlap on all separating axes.
struct Interval {
    double first=0,last=1;
    V normal{};
    bool intersect(const Box& target,const Box& moving,V displacement) {
        auto clip=[&](V axis) {
            double length2=dot(axis,axis);
            if(length2<1e-24) return true;
            axis=mul(axis,1/std::sqrt(length2));
            double bound=target.extent(axis)+moving.extent(axis);
            double x=dot(sub(moving.center,target.center),axis),v=dot(displacement,axis);
            if(v==0) return std::abs(x)<=bound;
            double enter=(-bound-x)/v,exit=(bound-x)/v;
            if(enter>exit) std::swap(enter,exit);
            if(enter>first) { first=enter; normal=mul(axis,v>0?-1:1); }
            last=std::min(last,exit);
            return first<=last;
        };
        for(V a:target.basis) if(!clip(a)) return false;
        if(moving.half==V{}) return true;
        for(V a:moving.basis) {
            if(!clip(a)) return false;
            for(V b:target.basis) if(!clip(cross(a,b))) return false;
        }
        return true;
    }
};

// At first contact an edge of one box intersects a face of the other.
// Clip the twelve edge segments against the other box's three slabs.
inline std::optional<V> edgeContact(const Box& a,const Box& b) {
    for(int i=0;i<3;++i) {
        int j=(i+1)%3,k=(i+2)%3;
        for(double u:{-1.,1.}) for(double v:{-1.,1.}) {
            V mid=add(a.center,add(mul(a.basis[j],u*dot(a.half,axes[j])),
                                   mul(a.basis[k],v*dot(a.half,axes[k]))));
            double hi=dot(a.half,axes[i]),lo=-hi;
            bool inside=true;
            for(int m=0;m<3;++m) {
                double h=dot(b.half,axes[m])+1e-9;
                double x=dot(sub(mid,b.center),b.basis[m]),slope=dot(a.basis[i],b.basis[m]);
                if(slope==0) {
                    if(std::abs(x)>h) { inside=false; break; }
                    continue;
                }
                double left=(-h-x)/slope,right=(h-x)/slope;
                if(left>right) std::swap(left,right);
                lo=std::max(lo,left);
                hi=std::min(hi,right);
                if(lo>hi) { inside=false; break; }
            }
            if(inside) return add(mid,mul(a.basis[i],(lo+hi)/2));
        }
    }
    return {};
}

// Between crossings of the six face planes, the closest feature is fixed.
// Solve squared distance to that face, edge or corner on each interval.
inline std::optional<SpatialHit> sphere(const Box& box,V origin,V d,double radius,double length) {
    V delta=sub(origin,box.center),start=sub(origin,box.closest(origin));
    if(dot(start,start)<=radius*radius) return {};
    std::array<double,8> times{0,1};
    int count=2;
    for(int i=0;i<3;++i) {
        double v=dot(d,box.basis[i]),h=dot(box.half,axes[i]);
        if(v==0) continue;
        for(double wall:{-h,h}) {
            double t=(wall-dot(delta,box.basis[i]))/v;
            if(t>0 && t<1) times[count++]=t;
        }
    }
    std::sort(times.begin(),times.begin()+count);
    for(int k=1;k<count;++k) {
        double lo=times[k-1],hi=times[k];
        if(lo==hi) continue;
        V a=add(origin,mul(d,lo)),b=add(origin,mul(d,hi));
        V offset=sub(a,box.closest(a)),velocity=sub(sub(b,box.closest(b)),offset);
        double aa=dot(velocity,velocity),ab=dot(offset,velocity),cc=dot(offset,offset)-radius*radius;
        double disc=ab*ab-aa*cc;
        if(cc>0 && (aa==0 || ab>=0 || disc<0)) continue;
        double u=cc<=0 ? 0 : cc/(std::sqrt(disc)-ab);
        if(u>1) continue;
        double t=lo+u*(hi-lo);
        V center=add(origin,mul(d,t)),contact=box.closest(center);
        return SpatialHit{t*length,contact,mul(sub(center,contact),1/radius)};
    }
    return {};
}
} // namespace spatial

inline bool overlapsPart(const DataModel::PartProperties& part,DataModel::Vector3 center,
                         double radius,DataModel::Vector3 halfSize) {
    using namespace spatial;
    Box target(part);
    if(radius>0) {
        V delta=sub(center,target.closest(center));
        return dot(delta,delta)<=radius*radius;
    }
    return Interval{}.intersect(target,Box(center,halfSize),{});
}

inline std::optional<SpatialHit> castPart(const DataModel::PartProperties& part,
        DataModel::Vector3 origin,DataModel::Vector3 direction,double radius,DataModel::Vector3 halfSize) {
    using namespace spatial;
    double length=std::sqrt(dot(direction,direction));
    if(!std::isfinite(length) || length==0) return {};
    Box target(part),moving(origin,halfSize);
    if(radius>0) return sphere(target,origin,direction,radius,length);
    Interval range;
    if(!range.intersect(target,moving,direction) || range.first==0) return {};
    moving.center=add(origin,mul(direction,range.first));
    V point=moving.center;
    if(halfSize!=V{}) {
        point=target.closest(point);
        if(moving.closest(point)!=point) {
            auto contact=edgeContact(moving,target);
            if(!contact) contact=edgeContact(target,moving);
            if(contact) point=target.closest(*contact);
        }
    }
    return SpatialHit{length*range.first,point,range.normal};
}
} // namespace rcc
