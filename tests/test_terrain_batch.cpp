#include "eleeveon/engine/TerrainBatch.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){TerrainBounds b{{-2,-1,10},{2,1,14}};b.include({3,4,15});assert(b.hi.x==3&&b.hi.y==4&&b.hi.z==15);assert(b.radius()>4);ViewCulling v({0,0,0},{0,0,1},{0,1,0},60,1,false);assert(v.visible(b.center(),b.radius()));TerrainBounds behind{{-1,-1,-20},{1,1,-18}};assert(!v.visible(behind.center(),behind.radius()));ViewCulling ortho({0,0,0},{0,0,1},{0,1,0},10,1,true);assert(ortho.visible(b.center(),b.radius()));}
