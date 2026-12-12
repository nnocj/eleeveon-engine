#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace eleeveon::engine {
// Policy only: no Android, Raylib or graphics context dependency.
struct MobileBudget {
 int fps=30, qualityCeiling=1;
 unsigned modelIdleFrames=300;
 std::size_t modelLimit=24, terrainMiB=8, terrainEntries=96;
};
class MobilePerformance {
 double recovery_=0, memoryHold_=0;
 int thermal_=0;
public:
 // Android thermal status: -1 unknown, 0 none, 1 light, 2 moderate, 3+ severe.
 // A low-memory event latches economy mode; no forced cleanup of live resources.
 void update(double elapsed,int thermal,bool lowMemory){
  const double dt=std::isfinite(elapsed)?std::clamp(elapsed,0.,1.):0.;
  memoryHold_=lowMemory?30.:std::max(0.,memoryHold_-dt);
  if(thermal<0||thermal>6){recovery_=0;return;}
  const int tier=thermal>=3?2:thermal>=2?1:0;
  if(tier>thermal_){thermal_=tier;recovery_=0;}
  else if(tier<thermal_){recovery_+=dt;if(recovery_>=20){--thermal_;recovery_=0;}}
  else recovery_=0;
 }
 MobileBudget budget()const{
  if(thermal_>=2||memoryHold_>0)return {thermal_>=2?20:30,-1,120,12,4,48};
  if(thermal_==1)return {24,0,180,18,6,72};
  return {};
 }
};
// Kept on the render thread; not accessed by the audio worker.
inline MobileBudget& mobileBudget(){static MobileBudget value;return value;}
}
