#include "eleeveon/engine/MobilePerformance.hpp"
#include "eleeveon/engine/AdaptiveQuality.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace eleeveon::engine;
static void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 MobilePerformance p;auto b=p.budget();check(b.fps==30&&b.modelLimit==24&&b.terrainMiB==8,"default budget");
 p.update(.1,-1,false);check(p.budget().fps==30,"unknown thermal safe default");
 p.update(.1,2,false);b=p.budget();check(b.fps==24&&b.qualityCeiling==0&&b.modelLimit==18,"moderate thermal");
 p.update(.1,3,false);b=p.budget();check(b.fps==20&&b.qualityCeiling==-1&&b.terrainMiB==4,"severe thermal");
 for(int i=0;i<19;i++)p.update(1,0,false);
 check(p.budget().fps==20,"avoid premature recovery");
 p.update(1,0,false);check(p.budget().fps==24,"step recovery");
 for(int i=0;i<20;i++)p.update(1,0,false);
 check(p.budget().fps==30,"full recovery");
 p.update(.01,0,true);check(p.budget().modelLimit==12&&p.budget().terrainEntries==48,"low memory");
 p.update(1000,-1,false);check(p.budget().modelLimit==12,"pause cannot expire memory pressure");
 for(int i=0;i<29;i++)p.update(1,-1,false);
 check(p.budget().modelLimit==24,"pressure expires after active time");
 p.update(.1,4,false);for(int i=0;i<100;i++)p.update(1,-1,false);
 check(p.budget().fps==20,"unknown cannot undo known thermal danger");
 p.update(std::numeric_limits<double>::quiet_NaN(),0,false);check(p.budget().fps==20,"invalid delta");
 AdaptiveQuality q;q.level=q.ceiling=1;
 for(int i=0;i<100;i++)q.sample(1./20,30);
 check(q.level<1,"mobile quality lowers when missing cap");
 for(int i=0;i<900;i++)q.sample(1./30,30);
 check(q.level==1,"30 fps mobile quality recovers");
 AdaptiveQuality desktop;desktop.level=-1;desktop.ceiling=1;
 for(int i=0;i<600;i++)desktop.sample(1./30);
 check(desktop.level==-1,"desktop recovery threshold unchanged");
 std::cout<<"Mobile performance policy: passed\n";
}
