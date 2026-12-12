#pragma once
#include <algorithm>
#include <cmath>
#include "ViewCulling.hpp"
namespace eleeveon::engine {
struct TerrainBounds {
 CullVec lo,hi;
 CullVec center() const {return {(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f};}
 float radius() const {auto d=sub(hi,lo);return .5f*std::sqrt(dot(d,d));}
 // Exact conservative AABB/frustum plane rejection, avoiding oversized vertical spheres.
 bool visible(const ViewCulling& v) const {
  if(!v.valid)return true;
  const auto c=sub(center(),v.origin);const auto e=sub(hi,center());
  auto outside=[&](CullVec n,float offset){return dot(c,n)+offset+std::abs(n.x)*e.x+std::abs(n.y)*e.y+std::abs(n.z)*e.z<0;};
  if(outside(v.forward,0))return false;
  for(float sign:{-1.f,1.f}){
   auto plane=[&](CullVec axis,float half){return v.ortho?CullVec{sign*axis.x,sign*axis.y,sign*axis.z}:CullVec{v.forward.x*half+sign*axis.x,v.forward.y*half+sign*axis.y,v.forward.z*half+sign*axis.z};};
   if(outside(plane(v.right,v.halfX),v.ortho?v.halfX:0)||outside(plane(v.up,v.halfY),v.ortho?v.halfY:0))return false;
  }return true;
 }
 float horizontalDistanceSquared(CullVec p) const {float x=std::max({lo.x-p.x,0.f,p.x-hi.x}),z=std::max({lo.z-p.z,0.f,p.z-hi.z});return x*x+z*z;}
 void include(CullVec p){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
};
}
