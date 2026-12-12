#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct CabinState {
 bool active=false; float yaw=0,pitch=0,x=0,z=-1.5f;
 void toggle(){active=!active; yaw=0;pitch=0;x=0;z=-1.5f;}
 void look(float dx,float dy){yaw=std::remainder(yaw+dx,6.2831853f);pitch=std::clamp(pitch+dy,-1.4f,1.4f);}
 void move(float dt,float forward,float side){dt=std::clamp(dt,0.f,.1f);float n=std::max(1.f,std::hypot(forward,side));x=std::clamp(x+(std::sin(yaw)*forward+std::cos(yaw)*side)*dt/n,-.48f,.48f);z=std::clamp(z+(std::cos(yaw)*forward-std::sin(yaw)*side)*dt/n,-2.1f,1.f);}
 void turn(float dt,float axis){yaw=std::clamp(yaw+std::clamp(dt,0.f,.1f)*axis,-1.2f,1.2f);}
};
}
