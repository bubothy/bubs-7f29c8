#pragma once
#include <cmath>
#include <numbers>

namespace rcc {
struct V2 { double x,y; bool operator==(const V2&) const=default; };
struct V3 {
    double x,y,z;
    bool operator==(const V3&) const=default;
};

// Columns are world-space Right, Up and Back. Local forward is negative Z.
struct Frame {
    V3 p{},x{1,0,0},y{0,1,0},z{0,0,1};
    bool operator==(const Frame&) const=default;
    V3 rotate(V3 v) const {
        return {x.x*v.x+y.x*v.y+z.x*v.z,
                x.y*v.x+y.y*v.y+z.y*v.z,
                x.z*v.x+y.z*v.y+z.z*v.z};
    }
    V3 point(V3 v) const {
        auto q=rotate(v);
        return {q.x+p.x,q.y+p.y,q.z+p.z};
    }
    Frame operator*(const Frame& b) const {
        return {point(b.p),rotate(b.x),rotate(b.y),rotate(b.z)};
    }
    Frame inverse() const {
        Frame f{{},{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};
        f.p=f.rotate({-p.x,-p.y,-p.z});
        return f;
    }
    static Frame rx(double t) {
        double c=std::cos(t),s=std::sin(t);
        return {{},{1,0,0},{0,c,s},{0,-s,c}};
    }
    static Frame ry(double t) {
        double c=std::cos(t),s=std::sin(t);
        return {{},{c,0,-s},{0,1,0},{s,0,c}};
    }
    static Frame rz(double t) {
        double c=std::cos(t),s=std::sin(t);
        return {{},{c,s,0},{-s,c,0},{0,0,1}};
    }
    // Simulation Euler convention, distinct from CFrame.Angles.
    static Frame eulerDegrees(V3 v) {
        constexpr double k=std::numbers::pi/180;
        return rz(v.z*k)*ry(v.y*k)*rx(v.x*k);
    }
    V3 degrees() const {
        constexpr double k=180/std::numbers::pi;
        double c=std::hypot(x.x,x.y);
        return {c<1e-12?0:k*std::atan2(y.z,z.z),k*std::atan2(-x.z,c),
                k*(c<1e-12?std::atan2(-y.x,y.y):std::atan2(x.y,x.x))};
    }
};
}
