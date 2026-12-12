#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
// Sample the camera boom in scene units, keeping the camera on the near side of obstacles.
template<class Blocked> float cameraClearance(float distance,Blocked blocked){
 if(distance<=0)return 1; int n=std::clamp(int(std::ceil(distance/.35f)),1,512);
 for(int i=1;i<=n;++i){float t=float(i)/n;if(blocked(t))return float(i-1)/n;}return 1;
}
inline float cameraRecovery(float current,float allowed,float dt){return allowed<current?allowed:std::min(allowed,current+(1-current)*(1-std::exp(-5*std::max(0.f,dt))));}
struct AirPose {float airborne=0,landing=0;bool wasAirborne=false;void step(bool grounded,float dt){dt=std::clamp(dt,0.f,.1f);if(grounded&&wasAirborne)landing=1;else landing=std::max(0.f,landing-dt*4);airborne+=(float(!grounded)-airborne)*(1-std::exp(-14*dt));wasAirborne=!grounded;}};
}
