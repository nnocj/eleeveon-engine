#include "eleeveon/engine/FacilityLayout.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(airportPavement(runwayX,2600));assert(airportPavement(runwayX-35,2600));assert(!airportPavement(runwayX+50,2600));assert(canopyDeck(-36,0,10)==10);assert(canopyDeck(-12,0,10)==16);}
