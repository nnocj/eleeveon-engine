#pragma once
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
// Preliminary drainage model in atlas units; elevations and velocities in metres.
struct InlandWater {float depth=0,surface=0,currentX=0,currentZ=0;};
inline float riverCenter(float z){return 14600+850*std::sin((z-30000)/1700);}
inline float riverWidth(float z){return 110+65*(34000-z)/3800;}
inline InlandWater inlandWater(float x,float z){
 if(!std::isfinite(x)||!std::isfinite(z)||z<30200||z>34000)return {};
 float center=riverCenter(z);
 float width=riverWidth(z);
 float edge=std::abs(x-center)/width;
 float end=std::clamp(std::min(z-30200.f,34000.f-z)/250.f,0.f,1.f);
 if(edge>=1||end<=0)return {};
 float depth=2.2f*(1-edge*edge)*end;
 float slope=850.f/1700.f*std::cos((z-30000)/1700);
 float speed=.8f*end/std::hypot(slope,1.f);
 return {depth,2.f+(z-30200)*.002f,-slope*speed,-speed};
}
inline float riverbed(float x,float z,float h){
 if(z<=30200||z>=34000)return h;
 float edge=std::abs(x-riverCenter(z))/riverWidth(z);
 if(edge>=2.5f)return h;
 float t=std::clamp((2.5f-edge)/1.5f,0.f,1.f);t=t*t*(3-2*t);
 float end=std::clamp(std::min(z-30200.f,34000.f-z)/250.f,0.f,1.f);
 auto w=inlandWater(x,z);float surface=2.f+(z-30200)*.002f;
 return h+(surface-w.depth-h)*t*end;
}
// Advect visual ripples downstream; no change to collision surface.
inline float riverRipple(float z,float seconds){
 if(!std::isfinite(z)||!std::isfinite(seconds))return 0;
 return .5f+.5f*std::sin(z*.075f+seconds*.6f);
}
inline float riverFoam(float side,float z,float seconds){
 return std::clamp((std::abs(side)-.78f)/.22f,0.f,1.f)*riverRipple(z,seconds);
}
}
