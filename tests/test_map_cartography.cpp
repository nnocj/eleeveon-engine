#include "eleeveon/engine/MapCartography.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){MapBox r{},bounds{0,0,200,100};std::vector<MapBox> occupied{{108,40,70,20}};assert(placeMapLabel(100,50,70,20,bounds,occupied,r));assert(!mapOverlap(r,occupied[0]));assert(r.x>=0);assert(!placeMapLabel(100,50,300,20,bounds,occupied,r));assert(mapScaleMeters(100,.01f)==1000);assert(mapScaleMeters(85,.1f)==50);assert(mapScaleMeters(0,1)==0);}
