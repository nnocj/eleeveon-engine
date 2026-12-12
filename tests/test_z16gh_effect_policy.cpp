#include "eleeveon/engine/MissionEffectPolicy.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){auto a=missionEffectGains(true,false,false,false,true,1,0);auto b=missionEffectGains(true,false,false,false,true,1,200000);assert(a[0]>b[0]&&b[0]>0);assert(missionEffectGains(false,false,true,true,false,1,0)[2]==0);assert(missionEffectGains(false,true,false,false,true,0,0)[1]>.3f);assert(missionEffectGains(false,false,false,false,false,0,0)[3]==0);assert(missionEffectGains(true,false,false,false,true,-1,0)[0]==0);}
