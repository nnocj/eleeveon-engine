#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct NaturalRegion { float valley=0, wetland=0; };
inline float regionFade(float d,float radius){float t=std::clamp(1.f-d/radius,0.f,1.f);return t*t*(3-2*t);}
inline NaturalRegion naturalRegion(float x,float z){
 NaturalRegion r;
 // Broad drainage corridor from the southern foothills toward the northern shore.
 if(x>10500 && x<18500 && z>29800 && z<35000){
  float center=14600+850*std::sin((z-30000)/1700);
  r.valley=regionFade(std::abs(x-center),1800)*regionFade(std::abs(z-32400),2600);
 }
 // Coastal floodplain, deliberately outside the airport reserve.
 if(x>22000 && x<29000 && z>26000 && z<30000)
  r.wetland=regionFade(std::hypot((x-25300)/1.5f,z-27800),1600);
 return r;
}
inline float shapeNaturalRegion(float h,NaturalRegion r){return std::max(0.f,h*(1-.48f*r.valley)*(1-.65f*r.wetland));}
}
