#include "eleeveon/engine/ArchitectureCache.hpp"
#include <cassert>
using namespace eleeveon::architecture;
int main(){MeshCache c(2);auto a=atlasArchetype("bungalow");assert(a);assert(!atlasArchetype("unknown"));auto& m=c.get(*a,10,12,4,1,0,true);assert(!m.empty());assert(&m==&c.get(*a,10,12,4,1,0,true));auto& n=c.get(*a,10,12,4,1,1,true);assert(n.front().color.r!=m.front().color.r);c.get(*a,11,12,4,1,0,false);assert(c.size()==2);assert(stablePalette("house")<4);}
