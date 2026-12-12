#include "eleeveon/engine/FacilityLayout.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(canopyContains(-36,0));assert(!canopyContains(0,2));assert(canopySurface(-36,10,10,12)==10);assert(canopySurface(0,10,10,12)==16);assert(canopySurface(36,10,10,12)==12);assert(canopyRailBlocks(0,1,0,1.4,16,16));assert(!canopyRailBlocks(0,1,0,1.4,10,16));}
