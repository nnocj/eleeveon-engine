#include "eleeveon/engine/RoadSurface.hpp"
#include "eleeveon/engine/CharacterPhysics.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t({});auto r=makeRoadSurface(t,{{0,0},{1000,0}},100,true);assert(ceilingHeight(0,4.2f,{r},{500,0})>5);assert(!std::isfinite(ceilingHeight(7,11.2f,{r},{500,0})));CharacterPhysics b;b.reset(10);b.step(.1f,0,false);assert(!b.grounded && b.height<10);}
