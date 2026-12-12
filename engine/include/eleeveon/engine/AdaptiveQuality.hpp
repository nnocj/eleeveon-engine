#pragma once
#include <cmath>
namespace eleeveon::engine {
// Conservative hysteresis: degrade quickly, recover slowly. No allocation.
struct AdaptiveQuality {
 int level=0; int ceiling=0; bool automatic=true; double elapsed=0; unsigned frames=0; int slow=0,fast=0;
 void reset(){elapsed=0;frames=0;slow=fast=0;}
 void cycle(){automatic=false;level=level>=3?-1:level+1;ceiling=level;reset();}
 void toggle(){automatic=!automatic;if(automatic)ceiling=level;reset();}
 bool sample(double dt,double target=60){
  if(!automatic||!std::isfinite(dt)||dt<=0||dt>1)return false;
  elapsed+=dt;++frames;if(elapsed<2)return false;
  double fps=frames/elapsed;elapsed=0;frames=0;
  slow=fps<(target==60?27:target*.83)?slow+1:0;fast=fps>(target==60?48:target*.94)?fast+1:0;
  int old=level;if(slow>=2&&level>-1){--level;reset();}else if(fast>=5&&level<ceiling){++level;reset();}
  return old!=level;
 }
};
}
