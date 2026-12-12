#include "eleeveon/engine/BuildingServices.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(fixtures(4,4,6,"school").empty());for(auto style:{"school","shops","market"}){auto fs=fixtures(12,12,7,style);assert(!fs.empty());for(auto f:fs)if(f.solid){assert(!wallBlocks(f.box,0,7,0,-5,0));assert(wallBlocks(f.box,f.box.x,f.box.z,f.box.x,f.box.z,0));}}}
