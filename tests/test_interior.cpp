#include "eleeveon/engine/InteriorLayout.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(publicInterior("school",6,6,7,.1f));assert(!publicInterior("house",6,6,7,.1f));auto walls=interiorWalls(6,6,7);for(auto w:walls)assert(!wallBlocks(w,0,5,0,0,0));bool blocked=false;for(auto w:walls)blocked|=wallBlocks(w,5,0,0,0,0);assert(blocked);}
