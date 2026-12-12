#pragma once
#include "BuildingGeometry.hpp"
namespace eleeveon::engine {
inline bool publicServiceStyle(const std::string& style){return style=="shops"||style=="market"||style=="school"||style=="hospital"||style=="hotel"||style=="office"||style=="mall";}
inline bool publicInterior(const std::string& style,float w,float d,float h,float relief){return publicServiceStyle(style)&&w>=4.5f&&d>=4.f&&h>=6.f&&relief<=.35f;}
inline std::vector<BuildingBox> interiorWalls(float w,float d,float h){
 float t=.18f, door=3.f, opening=4.6f, side=(w-door)/2;
 return {{-w/2+t/2,h/2,0,t,h,d,BuildingPart::Wall},{w/2-t/2,h/2,0,t,h,d,BuildingPart::Wall},{0,h/2,-d/2+t/2,w,h,t,BuildingPart::Wall},{-(door+side)/2,h/2,d/2-t/2,side,h,t,BuildingPart::Wall},{(door+side)/2,h/2,d/2-t/2,side,h,t,BuildingPart::Wall},{0,(h+opening)/2,d/2-t/2,door,h-opening,t,BuildingPart::Wall}};
}
// Swept horizontal segment against expanded wall bounds, with vertical overlap.
inline bool wallBlocks(const BuildingBox& b,float ax,float az,float bx,float bz,float feet,float radius=.85f,float height=4.2f){
 if(feet>=b.y+b.h/2||feet+height<=b.y-b.h/2)return false;
 float lo=0,hi=1; auto clip=[&](float a,float delta,float min,float max){if(std::abs(delta)<1e-6f)return a>=min&&a<=max;float u=(min-a)/delta,v=(max-a)/delta;if(u>v)std::swap(u,v);lo=std::max(lo,u);hi=std::min(hi,v);return lo<=hi;};
 return clip(ax,bx-ax,b.x-b.w/2-radius,b.x+b.w/2+radius)&&clip(az,bz-az,b.z-b.d/2-radius,b.z+b.d/2+radius);
}
}
