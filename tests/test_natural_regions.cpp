#include "eleeveon/engine/WorldCoasts.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){
 Terrain t(worldCoasts());
 auto v=naturalRegion(14600+850*std::sin(2400.f/1700),32400);assert(v.valley>.99f);
 assert(shapeNaturalRegion(20,v)<11);
 auto w=naturalRegion(25300,27800);assert(w.wetland>.99f);assert(shapeNaturalRegion(3,w)>0 && shapeNaturalRegion(3,w)<1.1f);
 assert(naturalRegion(33636,26000).wetland==0);assert(t.height({0,0})==0);
 for(int x=10000;x<30000;x+=100)for(int z=26000;z<35000;z+=100){float h=t.height({float(x),float(z)});assert(std::isfinite(h)&&h>=0);}
}
