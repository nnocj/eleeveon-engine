#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/NavigationSatellites.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
int main(){planet::Planet p;int cases=0,minVisible=24;double maxError=0;
 for(int id=0;id<navigation::satelliteCount;++id){auto a=navigation::satellitePosition(p,id,0),b=navigation::satellitePosition(p,id,600);assert(std::abs(planet::norm(a)-p.radius-navigation::orbitalAltitude)<1e-6);assert(planet::norm(a-b)>1000);}
 for(int hour=0;hour<24;hour+=2)for(int lat=-90;lat<=90;lat+=15)for(int lon=-180;lon<180;lon+=30){planet::Geo g{lat*planet::pi/180,lon*planet::pi/180,123.};auto f=navigation::receiver(p,g,hour*3600.,-2500.);assert(f.valid);assert(std::abs(f.clockBias+2500.)<.01);double error=planet::norm(planet::position(p,g)-planet::position(p,f.geo));assert(error<.01);maxError=std::max(maxError,error);minVisible=std::min(minVisible,f.visible);++cases;}
 auto denied=navigation::receiver(p,{0,0,0},0.,0.,89.9);assert(!denied.valid&&denied.visible<4);
 std::cout<<cases<<" ideal GPS fixes, minimum visible "<<minVisible<<", maximum position error "<<maxError<<" m\n";
}
