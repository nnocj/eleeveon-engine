#include "eleeveon/engine/PlanetaryHorizon.hpp"
#include <cassert>
using namespace eleeveon::engine::planet;
int main(){Planet p;assert(surfaceDrop(p,0)==0);assert(std::abs(surfaceDrop(p,1000)+1000000./(2*p.radius))<1e-8);assert(oceanExtensionHeight(p,4250,2000)==-1);assert(oceanExtensionHeight(p,5750,2000)<-2);assert(oceanExtensionHeight(p,-1750,2000)==oceanExtensionHeight(p,5750,2000));assert(atmosphereBlend(p,0)==1);assert(atmosphereBlend(p,10000)<.4);assert(std::abs(oceanExtensionHeight(p,4250.01,2000)+1)<1e-6);}
