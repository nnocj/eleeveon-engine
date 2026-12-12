#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace eleeveon::engine {
// Distant traffic is updated in staggered batches; nearby traffic always runs.
inline bool detailedTraffic(float dx,float dz){return dx*dx+dz*dz<=450.f*450.f;}
inline bool trafficBatch(std::size_t index,unsigned tick){return index%4==tick%4;}
inline unsigned trafficStride(float dx,float dz){return detailedTraffic(dx,dz)?1u:(dx*dx+dz*dz<=1200.f*1200.f?4u:8u);}
inline bool scheduledTraffic(std::size_t index,unsigned tick,unsigned stride){return stride<=1||index%stride==tick%stride;}
inline float trafficFrameTime(float dt){return std::isfinite(dt)?std::clamp(dt,0.f,.1f):0.f;}
}
