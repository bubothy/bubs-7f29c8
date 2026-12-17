#pragma once
#include "datamodel.h"

namespace rcc {
// Symmetric world-space inertia. Every contribution has the form
// w (|r|² I - r rᵀ), for a second moment about the assembly center.
struct Tensor {
    double xx=0,yy=0,zz=0,xy=0,xz=0,yz=0;
    void addMoment(V3 r,double w) {
        xx+=w*(r.y*r.y+r.z*r.z);
        yy+=w*(r.x*r.x+r.z*r.z);
        zz+=w*(r.x*r.x+r.y*r.y);
        xy-=w*r.x*r.y;
        xz-=w*r.x*r.z;
        yz-=w*r.y*r.z;
    }
    void addPart(const DataModel::PartProperties& p) {
        if(p.shape==DataModel::Shape::sphere) {
            const double moment=DataModel::mass(p)*p.size.x*p.size.x/10;
            xx+=moment; yy+=moment; zz+=moment;
            return;
        }
        auto f=Frame::eulerDegrees(p.orientation);
        auto d=p.size;
        if(p.shape==DataModel::Shape::capsule) {
            const double r=d.x/2, h=(d.y-d.x)/2;
            const double m=DataModel::mass(p), mc=m*(2*h)/(2*h+4*r/3), ms=m-mc;
            const double axial=mc*r*r/2+ms*2*r*r/5;
            const double transverse=mc*(r*r/4+h*h/3)+ms*(2*r*r/5+h*h+3*h*r/4);
            addMoment(f.x,axial/2);
            addMoment(f.z,axial/2);
            addMoment(f.y,transverse-axial/2);
            return;
        }
        if(p.shape==DataModel::Shape::cylinder) {
            const double m=DataModel::mass(p);
            addMoment(f.x,m*d.x*d.x/16);
            addMoment(f.y,m*d.y*d.y/12);
            addMoment(f.z,m*d.z*d.z/16);
            return;
        }
        double scale=DataModel::mass(p)/12;
        addMoment(f.x,scale*d.x*d.x);
        addMoment(f.y,scale*d.y*d.y);
        addMoment(f.z,scale*d.z*d.z);
    }
    V3 apply(V3 v) const {
        return {xx*v.x+xy*v.y+xz*v.z,xy*v.x+yy*v.y+yz*v.z,xz*v.x+yz*v.y+zz*v.z};
    }
    // LDLᵀ factorization for positive definite tensors. Degenerate geometry
    // has no stable inverse and cannot accept an angular velocity increment.
    V3 solve(V3 b) const {
        if(!(xx>0)) return {};
        double l21=xy/xx,l31=xz/xx,d2=yy-l21*xy;
        if(!(d2>0)) return {};
        double l32=(yz-l31*xy)/d2,d3=zz-l31*xz-l32*l32*d2;
        if(!(d3>0)) return {};
        double q=b.y-l21*b.x;
        double z=(b.z-l31*b.x-l32*q)/d3;
        double y=q/d2-l32*z;
        return {b.x/xx-l21*y-l31*z,y,z};
    }
};

struct AssemblyInertia {
    double mass=0;
    V3 center{};
    bool anchored=false;
    Tensor inertia{};
    V3 offset(V3 p) const {return {p.x-center.x,p.y-center.y,p.z-center.z};}
    // The orbital contribution comes from the linear impulse at each member
    // center. Only that member's own spin belongs in its angular impulse.
    DataModel::Impulses distribute(const DataModel::PartProperties& p,V3 linear,V3 spin) const {
        auto r=offset(p.position);
        double m=DataModel::mass(p);
        Tensor local;
        local.addPart(p);
        return {{m*(linear.x+spin.y*r.z-spin.z*r.y),
                 m*(linear.y+spin.z*r.x-spin.x*r.z),
                 m*(linear.z+spin.x*r.y-spin.y*r.x)},local.apply(spin)};
    }
};

template<class Entries,class Members>
AssemblyInertia componentInertia(const Entries& entries,const Members& members) {
    AssemblyInertia a;
    for(auto id:members) {
        auto& p=entries.at(id).last;
        double m=DataModel::mass(p);
        a.mass+=m;
        a.anchored|=p.anchored;
        a.center.x+=m*p.position.x;
        a.center.y+=m*p.position.y;
        a.center.z+=m*p.position.z;
    }
    if(!(a.mass>0)) return a;
    a.center={a.center.x/a.mass,a.center.y/a.mass,a.center.z/a.mass};
    for(auto id:members) {
        auto& p=entries.at(id).last;
        a.inertia.addPart(p);
        a.inertia.addMoment(a.offset(p.position),DataModel::mass(p));
    }
    return a;
}

template<class Entries>
AssemblyInertia assemblyInertia(const DataModel::Topology& graph,const Entries& entries,DataModel::Id id) {
    return componentInertia(entries,graph.connected(id));
}
}
