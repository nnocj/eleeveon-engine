#include "eleeveon/engine/PlanetaryView.hpp"
#include <cassert>
using namespace eleeveon::engine::planet;
int main(){Planet p;auto a=observer(p,0),b=observer(p,10000),c=observer(p,100000);assert(a.sky==1);assert(b.sky<a.sky&&c.sky<b.sky);assert(c.horizonMeters>b.horizonMeters);assert(b.dip>0);assert(cloudVisibility(0,650)==1);assert(cloudVisibility(2000,650)==0);assert(localSolarMinute(0,{0,-pi/2,0})==1080);}
