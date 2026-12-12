#include "eleeveon/engine/RoadEngineering.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface r;r.sections=roadSections({{0,0},{240,0}});r.width=40;r.heights.assign(r.sections.size(),8);assert(barrierCrossing(r,{100,0},{100,30},8,1.8f));assert(!barrierCrossing(r,{100,0},{100,30},0,4.2f));assert(!barrierCrossing(r,{10,0},{10,30},8,1.8f));assert(!barrierCrossing(r,{230,0},{230,30},8,1.8f));assert(barrierCrossing(r,{100,30},{100,0},8,1.8f));assert(!barrierCrossing(r,{100,0},{130,0},8,1.8f));assert(!barrierCrossing(r,{100,0},{100,30},10,1.8f));}
