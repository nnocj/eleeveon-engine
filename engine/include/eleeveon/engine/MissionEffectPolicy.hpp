#pragma once
#include <array>
#include <algorithm>
namespace eleeveon::engine::space {
inline std::array<float,4> missionEffectGains(bool thrust,bool reentry,bool eva,bool emergency,bool cabin,double throttle,double altitude){
 const float air=float(std::clamp(1.-altitude/100000.,0.,1.));
 return {thrust?float(std::clamp(throttle,0.,1.))*(.16f+.34f*air):0.f,reentry?.4f:0.f,eva&&!emergency?.28f:0.f,cabin&&!eva?.12f:0.f};
}
}
