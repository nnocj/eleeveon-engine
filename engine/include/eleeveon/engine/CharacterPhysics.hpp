#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
// Scene units, seconds. Ground is a sampled support surface.
struct CharacterPhysics {
 float height=0, velocity=0; bool grounded=true;
 void reset(float ground){height=ground;velocity=0;grounded=true;}
 void step(float dt,float ground,bool jump){
  dt=std::clamp(dt,0.f,.1f);
  if(grounded && jump){velocity=3.8f;grounded=false;}
  if(grounded && std::abs(height-ground)<=.65f){reset(ground);return;}
  grounded=false;
  velocity-=float(space::zevotuGravity)*dt; height+=velocity*dt;
  if(height<=ground)reset(ground);
 }
 static bool allowsSlope(float from,float to,float distance){return to<=from || (distance>0 && (to-from)/distance<=.85f);}
};
}
