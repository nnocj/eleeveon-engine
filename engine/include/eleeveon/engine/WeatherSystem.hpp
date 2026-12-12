#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct WeatherEffects {float transmission,wetness,wind,rain,fog;};
inline WeatherEffects weatherEffects(bool cloudy,bool rain,bool storm){if(storm)return {.48f,1,1,1,.004f};if(rain)return {.68f,.85f,.55f,.65f,.0025f};if(cloudy)return {.83f,0,.3f,0,.0008f};return {1,0,.15f,0,.0002f};}
inline float visibility(float distance,float fog){return std::exp(-std::max(0.f,distance)*fog);}
inline float windOffset(float x,float z,float height,float time,float strength){return std::sin(time*1.8f+x*.13f+z*.09f)*height*.045f*strength;}
inline float waveHeight(float x,float z,float time,float wind){return (.04f+.12f*wind)*std::sin(x*.23f+z*.17f-time*1.6f);}
inline float headlightContribution(float dx,float dz,float heading){float d=std::hypot(dx,dz);if(d<.01f||d>=35)return 0;float dot=(dx*std::sin(heading)+dz*std::cos(heading))/d;return std::clamp((dot-.82f)/.18f,0.f,1.f)*std::pow(1-d/35,2.f);}
}
