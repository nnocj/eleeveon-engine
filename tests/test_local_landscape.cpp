#include "eleeveon/engine/LocalLandscape.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(landscapeSector(-1)==-1);assert(landscapeSector(128)==1);auto w=landscapeWindow(20,10,80000,40000);assert(w.x1-w.x0==7680);assert(w.z1-w.z0==7680);assert(firstLandscapeSample(101,150)==250);assert(firstLandscapeSample(250,150)==250);auto edge=landscapeWindow(0,0,80000,40000);assert(edge.x0==0&&edge.z0==0);}
