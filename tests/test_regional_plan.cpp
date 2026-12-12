#include "eleeveon/engine/RegionalPlan.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::region;
int main(){assert(std::abs(sideMetres()*sideMetres()-targetAreaM2)<1e-6);assert(atlasToMetres(40000)==4000);assert(metresToAtlas(4000)==40000);assert(inLegacy({4000,4000}));assert(!inExtension({4000,4000}));assert(inExtension({5000,4000}));assert(!inTarget({6000,0}));assert(!inTarget({NAN,0}));assert(chunksPerSide()==45);assert(chunkFor({5000,4000}).x==39);assert(chunkFor({-1,0}).x==-1);assert(allocatedArea()==32);std::cout<<"Regional planning tests passed\n";}
