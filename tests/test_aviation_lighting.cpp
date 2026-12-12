#include "eleeveon/engine/AviationLighting.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){auto parked=aviationLights(0,false,false,false,false,true);assert(parked.navigation&&parked.cabin&&!parked.beacon&&!parked.strobe&&!parked.landing&&!parked.taxi);auto taxi=aviationLights(0,true,false,false,true,false);assert(taxi.taxi&&taxi.beacon&&!taxi.strobe&&!taxi.landing);auto flight=aviationLights(0,true,true,false,true,false);assert(flight.strobe&&flight.landing&&!flight.taxi);assert(!aviationLights(.5,true,true,false,true,false).strobe);assert(aviationLights(1.2,true,true,false,true,false).strobe);}
