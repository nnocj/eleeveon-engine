#include "eleeveon/engine/Terrain.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;Terrain t({{{10000,30000},{20000,30000},{20000,35000},{10000,35000}}});for(float z=30500;z<33700;z+=25){float x=riverCenter(z);auto w=inlandWater(x,z);assert(std::abs(t.height({x,z})-(w.surface-w.depth))<.001f);assert(riverbed(x+1000,z,20)==20);assert(w.currentZ<0);}}
