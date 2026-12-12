#include "eleeveon/engine/DestinationDescent.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::space;
int main(){Flight f;f.stage=1;f.dry=1000;f.fuel=50000;DestinationOrbit o;assert(o.establish(7,{1,0,0},0));DestinationDescent d;assert(d.begin(o,f));assert(d.altitude>199999&&d.horizontal>1000);for(int i=0;i<200000&&d.active;++i)d.step(.05,1);std::cout<<d.altitude<<' '<<d.speed<<' '<<d.fuel<<' '<<d.landed<<'\n';assert(d.landed&&d.fuel<f.fuel);f.fuel=0;DestinationDescent e;assert(e.begin(o,f));e.step(.05,1);assert(e.appliedThrottle==0&&e.fuel==0);}
