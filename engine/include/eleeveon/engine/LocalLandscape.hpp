#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct LandscapeWindow { int x0,z0,x1,z1; };
inline int landscapeSector(float metres){return int(std::floor(metres/128.f));}
inline LandscapeWindow landscapeWindow(int sx,int sz,int width,int height){
 // 320 m margin covers all current vegetation presets and shadows.
 return {std::max(0,sx*1280-3200),std::max(0,sz*1280-3200),std::min(width,(sx+1)*1280+3200),std::min(height,(sz+1)*1280+3200)};
}
inline int firstLandscapeSample(int lower,int step){return lower<=100?100:100+((lower-100+step-1)/step)*step;}
}
