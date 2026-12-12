#include "eleeveon/engine/RoadSurface.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t({});auto r=makeRoadSurface(t,{{0,0},{1000,0}},100,true);assert(r.sample({500,0})>6);assert(supportHeight(0,0,{r},{500,0})==0);assert(supportHeight(0,7,{r},{500,0})>6);assert(supportHeight(0,0,{r},{0,0})>.4);assert(ceilingHeight(5,8,{r},{500,0})<8);assert(std::isinf(ceilingHeight(8,10,{r},{500,0})));assert(streetlightsOn(.1,1));assert(!streetlightsOn(1,1));}
