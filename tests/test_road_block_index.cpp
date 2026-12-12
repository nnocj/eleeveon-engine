#include "eleeveon/engine/RoadTunnel.hpp"
#include <cassert>
#include <random>
using namespace eleeveon::engine;
int main(){Terrain t({});RoadSurface a;a.width=100;a.sections=roadSections({{0,0},{12000,0},{12000,10000},{0,10000}},30);a.heights.assign(a.sections.size(),5);auto b=a;b.buildBlocks();std::mt19937 rng(7);std::uniform_real_distribution<float> x(-200,12200),z(-200,10200);for(int i=0;i<2000;++i){Point2 p{x(rng),z(rng)},q{p.x+80,p.z+80};assert(a.sample(p)==b.sample(p));assert(hazardousEdgeCrossing(a,t,p,q,5,2)==hazardousEdgeCrossing(b,t,p,q,5,2));assert(tunnelCeiling(a,t,p,0)==tunnelCeiling(b,t,p,0));}assert(!b.overlaps({-10000,-10000},{-9000,-9000},50));assert(b.overlaps({-100,0},{100,0},50));size_t rejected=0;b.visitSegments({-10000,-10000},{-9000,-9000},50,[&](size_t){++rejected;});assert(rejected==0);size_t count=0;b.visitSegments({100,0},{100,0},50,[&](size_t){++count;});assert(count<100&&count<a.sections.size()/5);}
