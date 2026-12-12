#include "eleeveon/engine/HydroPower.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){HydroGrid g;auto initial=g.storage;g.step(10,12,1);assert(g.storage==initial-230);assert(g.generatedKW>3000);assert(g.deliveredKW[0]==600);g.connected[0]=false;g.step(1,0,1);assert(g.deliveredKW[0]==0);g.storage=0;g.step(1,0,1);assert(g.generatedKW==0);g.storage=g.capacity;g.step(10,100,0);assert(g.spillM3==1000);assert(g.storage==g.capacity);g.step(1,0,0);assert(g.generatedKW==0);}
