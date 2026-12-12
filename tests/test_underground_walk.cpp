#include "eleeveon/engine/UndergroundWalk.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){
 for(int r=0;r<2;++r){UndergroundWalk w;w.enter(r,false);assert(w.active()&&w.exitEnd()==0);auto a=w.position();assert(w.length()>100);w.step(1,1,10);assert(w.exitEnd()==-1&&w.lateral==2);w.step(1,-1,10000);assert(w.exitEnd()==1&&w.lateral==-2);auto b=w.position();assert(std::hypot(a.x-b.x,a.z-b.z)>100);w.step(-1,0,10000);assert(w.exitEnd()==0);w.enter(r,true);assert(w.exitEnd()==1);}
}
