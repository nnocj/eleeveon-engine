#pragma once
#include <cmath>
namespace eleeveon::engine {
// Hysteresis avoids repeated pause/resume near silence.
inline bool streamWanted(bool active,float gain){return std::isfinite(gain)&&gain>(active?.0001f:.001f);}
struct AudioServiceStats {
 unsigned long long ticks=0,late=0; double maxGapMs=0,maxServiceMs=0;
 void record(double gap,double service){++ticks;if(gap>40)++late;if(gap>maxGapMs)maxGapMs=gap;if(service>maxServiceMs)maxServiceMs=service;}
};
}
