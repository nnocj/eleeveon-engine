#include "eleeveon/engine/AirportPassengers.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){for(int i=0;i<airportPassengerCount;++i){bool seen[7]={};int aircraft=(i/3)%2;for(int t=-900;t<1800;++t){auto p=airportPassenger(t,i),q=airportPassenger(t+1,i);assert(std::isfinite(p.x)&&std::isfinite(p.z));assert(!(std::abs(p.x-(runwayX-112))<11 && std::abs(p.z-runwayZ)<75));assert(std::hypot(q.x-p.x,q.z-p.z)<1.5f);assert(p.visible==(p.phase!=PassengerPhase::Onboard));auto op=airportOperation(t,aircraft);if(op.phase!=AirportPhase::Parked)assert(p.phase==PassengerPhase::Onboard);seen[int(p.phase)]=true;}for(bool v:seen)assert(v);}}
