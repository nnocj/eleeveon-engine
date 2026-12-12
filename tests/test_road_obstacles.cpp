#include "eleeveon/engine/RoadSurface.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface r;r.sections=roadSections({{0,0},{100,0}});r.width=20;r.heights.assign(r.sections.size(),3);assert(deckSideBlocks(r,{50,20},{50,0},0,4.2f));assert(!deckSideBlocks(r,{50,20},{50,0},-5,4.2f));assert(!deckSideBlocks(r,{50,20},{50,0},3,4.2f));}
