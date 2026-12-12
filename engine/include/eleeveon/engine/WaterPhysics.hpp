#include "eleeveon/engine/RegionalPlan.hpp"
#pragma once
#include "Terrain.hpp"
namespace eleeveon::engine {
inline constexpr float seaLevel=-1.f;
inline float waterWave(float x,float z,float time,float wind=.4f){
 return (.045f+.075f*std::clamp(wind,0.f,1.f))*(std::sin(x*.17f+z*.08f-time*1.8f)+.5f*std::sin(z*.23f-x*.04f+time*1.2f));
}
inline bool openWater(Point2 p,const std::vector<Coast>& coasts){
 if(!std::isfinite(p.x)||!std::isfinite(p.z)||p.x<0||p.z<0||p.x>region::sideAtlasUnits()||p.z>region::sideAtlasUnits())return false;
 for(const auto& c:coasts)if(inside(p,c))return false;
 return true;
}
inline void swimVertical(float& height,float& velocity,float dt,float surface,float dive=0.f){
 dt=std::clamp(dt,0.f,.025f); const float target=surface-1.15f-std::clamp(dive,0.f,1.f)*2.5f;
 velocity+=(18.f*(target-height)-8.f*velocity)*dt;
 velocity=std::clamp(velocity,-4.f,4.f);height+=velocity*dt;
}
// Bounded coastal current in metres per second; coordinates are atlas units.
inline Point2 coastalCurrent(Point2 p,float time){
 return {.28f*std::sin(p.z*.0007f+time*.04f),.22f*std::cos(p.x*.0006f-time*.03f)};
}
inline constexpr float swimSpeedFactor=.36f;
}
