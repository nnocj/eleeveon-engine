#pragma once
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
struct UtilitySpec {float height, radius, arm;};
inline UtilitySpec utilityPole(bool wood){return wood?UtilitySpec{9,.16f,1.2f}:UtilitySpec{11,.20f,1.5f};}
inline float cableHeight(float a,float b,float t,float sag){t=std::clamp(t,0.f,1.f);return a+(b-a)*t-4*std::max(0.f,sag)*t*(1-t);}
inline float towerWidth(float height,float fraction){return height*(.16f-.135f*std::clamp(fraction,0.f,1.f));}
}
