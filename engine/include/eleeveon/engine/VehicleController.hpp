#pragma once
#include "VehicleGeometry.hpp"
namespace eleeveon::engine {
struct DrivenVehicle { VehicleDesign design; VehiclePhysics motion; float height=0; bool lights=false; };
template<class Clear> bool driveStep(DrivenVehicle& v,float dt,VehicleInput input,float grade,Clear clear,float traction=1.f){
 auto next=v.motion;next.step(dt,input,grade,traction);next.updateLights(dt,input);
 if(clear(next)){v.motion=next;return true;}
 // Try tangential movement along either world axis, without crossing the obstacle.
 auto a=next,b=next;a.x=v.motion.x;b.z=v.motion.z;
 bool ca=clear(a),cb=clear(b);
 if(ca||cb){auto slide=ca&&(!cb||std::abs(a.z-v.motion.z)>std::abs(b.x-v.motion.x))?a:b;
 if(std::hypot(slide.x-v.motion.x,slide.z-v.motion.z)>1e-5f){slide.speed*=.55f;v.motion=slide;return true;}}
 // Keep steering responsive after impact so reversing can free the vehicle.
 v.motion.heading=next.heading;v.motion.steeringAngle=next.steeringAngle;v.motion.speed=0;v.motion.updateLights(dt,input);return false;
}
}
