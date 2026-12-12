#include "eleeveon/engine/FlightPresentation.hpp"
#include <cassert>
#include <cstring>
using namespace eleeveon::engine;
int main(){AircraftPhysics a;a.position.y=1000;a.telemetry.airspeed=50;a.telemetry.density=1.225;a.telemetry.verticalSpeed=-2;auto f=flightInstruments(a);assert(std::abs(f.indicatedKnots-97.1922)<.01);assert(std::abs(f.altitudeFeet-3280.84)<.01);assert(f.verticalFeetPerMinute<0);assert(f.heading==0);assert(!std::strcmp(airportBoard(-5,0).announcement,"Final boarding call"));assert(!std::strcmp(airportBoard(450+250,1).status,"Landed"));for(int t=-900;t<1800;++t)for(int i=0;i<2;++i){auto b=airportBoard(t,i);assert(b.nextDeparture>=0&&b.nextDeparture<=900);}}
