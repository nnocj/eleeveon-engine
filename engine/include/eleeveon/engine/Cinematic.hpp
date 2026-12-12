#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct CinematicShot {float x,z,angle,radius,height,fade; int minute;};
inline CinematicShot cinematicShot(float seconds){
 const float t=std::max(0.f,seconds); const int i=int(std::fmod(t,20.f)/5.f); const float u=std::fmod(t,5.f)/5.f;
 constexpr float x[]={12300,13150,13500,18800.455},z[]={13620,13500,35000,13500},r[]={100,65,145,180},h[]={65,28,100,95};
 constexpr int minutes[]={370,480,1080,1040};
 return {x[i],z[i],.4f+i*1.4f+u*.65f,r[i],h[i],std::clamp(std::min(u,1-u)*8.f,0.f,1.f),minutes[i]};
}
}
