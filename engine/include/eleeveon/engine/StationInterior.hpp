#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct StationInterior {
 bool active=false; float x=0,z=0,yaw=0;
 bool enter(bool docked){if(!docked)return false;active=true;x=0;z=0;yaw=0;return true;}
 bool leave(){if(std::hypot(x,z)>1.3f)return false;active=false;return true;}
 void step(float dt,float forward,float side,float turn){if(!active)return;dt=std::clamp(dt,0.f,.1f);yaw+=turn*dt;float n=std::max(1.f,std::hypot(forward,side));x=std::clamp(x+(std::sin(yaw)*forward+std::cos(yaw)*side)*dt*2/n,-1.25f,1.25f);z=std::clamp(z+(std::cos(yaw)*forward-std::sin(yaw)*side)*dt*2/n,-.3f,12.f);}
};
}
