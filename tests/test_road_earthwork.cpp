#include "eleeveon/engine/RoadEngineering.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(roadEarthworkRun(4)>roadEarthworkRun(-4));assert(roadEarthworkRun(100)==120);assert(roadEarthworkWeight(10,20,4)==1);assert(roadEarthworkWeight(100,20,4)==0);assert(roadEarthworkWeight(60,20,4)==.5f);assert(roadEarthworkWeight(60,20,-4)==0);}
