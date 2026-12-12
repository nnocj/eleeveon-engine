#pragma once
#include "ArchitectureCatalog.hpp"
namespace eleeveon::architecture {
// Local-space solid volumes; transform world positions into building coordinates first.
inline bool containsSolid(const std::vector<Volume>& vs,float x,float y,float z,float radius=0){
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(radius)||radius<0)return false;
 for(const auto& v:vs){if(y<0||y>v.height)continue;float a=v.yaw*.01745329252f,dx=x-v.x,dz=z-v.z;float u=dx*std::cos(a)-dz*std::sin(a),t=dx*std::sin(a)+dz*std::cos(a);float ex=std::max(0.f,std::abs(u)-v.width*.5f),ez=std::max(0.f,std::abs(t)-v.depth*.5f);if(std::hypot(ex,ez)<=radius)return true;}return false;
}
}
