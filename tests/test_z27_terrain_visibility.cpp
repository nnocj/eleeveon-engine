#include "eleeveon/engine/TerrainBatch.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){ViewCulling v({0,0,0},{0,0,1},{0,1,0},60,1,false);TerrainBounds a{{-2,-100,10},{2,200,14}},b{{100,-100,10},{104,200,14}},c{{-2,-100,-20},{2,200,-10}};assert(a.visible(v));assert(!b.visible(v));assert(!c.visible(v));assert(a.horizontalDistanceSquared({0,999,12})==0);assert(a.horizontalDistanceSquared({5,0,18})==25);ViewCulling o({0,0,0},{0,0,1},{0,1,0},10,1,true);assert(a.visible(o));assert(!b.visible(o));TerrainBounds edge{{5,-1,10},{8,1,12}};assert(edge.visible(v));}
