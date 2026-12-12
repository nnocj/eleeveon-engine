#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
// Finite-radius, smooth attenuation; all distances in world metres.
inline float pointLight(float dx,float dy,float dz,float radius){
 if(radius<=0)return 0;
 const float d2=dx*dx+dy*dy+dz*dz;
 const float t=std::clamp(1.f-d2/(radius*radius),0.f,1.f);
 return t*t;
}
inline float spotLight(float dx,float dy,float dz,float heading,float radius){
 const float d=std::sqrt(dx*dx+dy*dy+dz*dz);
 if(d<.001f)return 1;
 const float dot=(dx*std::sin(heading)+dz*std::cos(heading))/d;
 const float cone=std::clamp((dot-.82f)/.15f,0.f,1.f);
 return pointLight(dx,dy,dz,radius)*cone*cone;
}
inline float addLightChannel(float base,float source,float strength){
 return std::clamp(base+source*std::clamp(strength,0.f,1.f),0.f,255.f);
}
}
