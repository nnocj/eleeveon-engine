#include "eleeveon/engine/FacilityLayout.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(airportFlight(0).altitude==0);assert(airportFlight(12).altitude==0);assert(airportFlight(40).altitude==150);assert(airportFlight(100).altitude==0);assert(airportFlight(120).z==airportFlight(0).z);for(int i=0;i<1200;++i){auto a=airportFlight(i*.1f),b=airportFlight((i+1)*.1f);assert(a.altitude>=0);assert(std::hypot(a.x-b.x,a.z-b.z)<10);}}
