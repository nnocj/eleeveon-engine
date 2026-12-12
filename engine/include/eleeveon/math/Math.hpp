#pragma once
#include <cmath>
#include <stdexcept>
namespace eleeveon::math {
inline constexpr double pi=3.1415926535897932384626433832795;
struct Vec3 {
    double x=0,y=0,z=0;
    bool finite() const {return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
    Vec3 operator+(Vec3 b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec3 operator-(Vec3 b) const {return {x-b.x,y-b.y,z-b.z};}
    Vec3 operator-() const {return {-x,-y,-z};}
    Vec3 operator*(double s) const {return {x*s,y*s,z*s};}
    Vec3 operator/(double s) const {if(!std::isfinite(s)||s==0)throw std::domain_error("invalid vector divisor");return {x/s,y/s,z/s};}
    double dot(Vec3 b) const {return x*b.x+y*b.y+z*b.z;}
    Vec3 cross(Vec3 b) const {return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double norm() const {return std::hypot(x,y,z);}
    Vec3 normalized() const {return *this/norm();}
};
inline Vec3 operator*(double s,Vec3 v){return v*s;}
struct Quaternion {
    double w=1,x=0,y=0,z=0;
    Quaternion normalized() const {double n=std::hypot(std::hypot(w,x),std::hypot(y,z));if(n==0||!std::isfinite(n))throw std::domain_error("invalid quaternion");return {w/n,x/n,y/n,z/n};}
    Quaternion conjugate() const {return {w,-x,-y,-z};}
    Quaternion operator*(Quaternion b) const {return {w*b.w-x*b.x-y*b.y-z*b.z,w*b.x+x*b.w+y*b.z-z*b.y,w*b.y-x*b.z+y*b.w+z*b.x,w*b.z+x*b.y-y*b.x+z*b.w};}
    static Quaternion axisAngle(Vec3 axis,double radians){if(!std::isfinite(radians))throw std::domain_error("invalid angle");axis=axis.normalized();double h=radians/2,s=std::sin(h);return {std::cos(h),axis.x*s,axis.y*s,axis.z*s};}
    Vec3 rotate(Vec3 v) const {auto q=normalized();auto r=q*Quaternion{0,v.x,v.y,v.z}*q.conjugate();return {r.x,r.y,r.z};}
};
// Rigid transform maps local points/vectors into the parent reference frame.
struct Transform {
    Vec3 translation{};Quaternion rotation{};
    Vec3 point(Vec3 p) const {return translation+rotation.rotate(p);}
    Vec3 direction(Vec3 d) const {return rotation.rotate(d);}
    Transform inverse() const {auto r=rotation.normalized().conjugate();return {r.rotate(-translation),r};}
    Transform operator*(const Transform& child) const {return {point(child.translation),(rotation.normalized()*child.rotation.normalized()).normalized()};}
};
// Column-major affine matrix, suitable for a future renderer adapter, no graphics API types.
struct Mat4 {
    double m[16]{};
    static Mat4 rigid(const Transform& t){auto a=t.direction({1,0,0}),b=t.direction({0,1,0}),c=t.direction({0,0,1});return {{a.x,a.y,a.z,0,b.x,b.y,b.z,0,c.x,c.y,c.z,0,t.translation.x,t.translation.y,t.translation.z,1}};}
    Vec3 point(Vec3 p)const{return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};}
};
}
