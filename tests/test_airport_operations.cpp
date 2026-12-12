#include "eleeveon/engine/AirportOperations.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int i=0;i<9000;++i){double t=i*.1;auto a=airportOperation(t,0),b=airportOperation(t,1);assert(!(a.runwayReserved&&b.runwayReserved));for(int j=0;j<2;++j){auto p=airportOperation(t,j),q=airportOperation(t+.1,j);assert(std::hypot(p.pose.x-q.pose.x,p.pose.z-q.pose.z)<12);if(p.phase!=AirportPhase::Circuit)assert(airportPavement(p.pose.x,p.pose.z));}}assert(airportOperation(118,0).pose.altitude==0);assert(airportOperation(174,0).pose.altitude>100);assert(airportOperation(246,0).pose.altitude==0);assert(airportOperation(85,0).phase==AirportPhase::HoldShort);}
