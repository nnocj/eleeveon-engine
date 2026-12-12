#pragma once
#include "Aerospace.hpp"
namespace eleeveon::engine::space {
inline Vec orbitalLocal(Vec origin,Vec object){double r=norm(origin);if(r<1)return {};auto f=planet::frame(Planet{},planet::geographic(Planet{},origin));Vec d=object-origin;return {dot(d,f.east),dot(d,f.up),dot(d,f.south)};}
inline double skyLongitude(Vec p){return std::atan2(p.z,p.x);}
inline int nextOrbitalCamera(int mode){return (mode+1)%7;}
inline float orbitalCameraOffset(int mode){return mode==1?2.4f:mode==3?1.5707963f:mode==4?0.f:-.66f;}
inline float orbitalCameraDistance(int mode){return mode==2?24.f:mode==5?120.f:62.f;}
}
