#pragma once
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
struct SkyVector {float x,y,z;};
inline SkyVector sunDirection(int minute){
 constexpr float pi=3.14159265358979323846f;
 float a=((minute%1440+1440)%1440-360)*pi/720.f;
 return {-std::cos(a),std::sin(a),0};
}
inline float ambientLight(float daylight){return .24f+.76f*std::clamp(daylight,0.f,1.f);}
}
