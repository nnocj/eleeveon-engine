#pragma once
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
inline float smoothAngle(float from,float to,float rate,float dt){return from+std::remainder(to-from,6.283185307f)*(1-std::exp(-rate*std::max(0.f,dt)));}
struct FollowCamera {
 float heading=3.14159265f, motion=0, hold=0, x=0,z=0; bool valid=false;
 void reset(){valid=false;motion=0;hold=0;}
 void manual(float seconds=1.2f){hold=seconds;}
 void step(float px,float pz,float dt,bool follow,float& yaw,float rate=2.5f){
  if(dt<=0)return; hold=std::max(0.f,hold-dt);
  if(!valid){x=px;z=pz;valid=true;heading=yaw+3.14159265f;return;}
  float dx=px-x,dz=pz-z;x=px;z=pz;float distance=std::hypot(dx,dz);
  bool moving=distance>0.001f&&distance<100.f*dt;
  motion+=(float(moving)-motion)*(1-std::exp(-10.f*dt));
  if(moving){float desired=std::atan2(dx,dz);heading=smoothAngle(heading,desired,12.f,dt);
   if(follow&&hold<=0)yaw=smoothAngle(yaw,desired+3.14159265f,rate,dt);}
 }
};
}
