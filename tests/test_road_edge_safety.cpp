#include "eleeveon/engine/RoadEdgeSafety.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t({});RoadSurface r;r.width=100;r.sections=roadSections({{0,0},{300,0}},30);r.heights.assign(r.sections.size(),5);assert(hazardousRoadEdge(r,t,3,1));assert(hazardousEdgeCrossing(r,t,{75,0},{75,70},5,1.8f));assert(!hazardousEdgeCrossing(r,t,{75,0},{75,70},8,1.8f));assert(!hazardousEdgeCrossing(r,t,{5,0},{5,70},5,1.8f));RoadSurface o; o.width=100; o.sections=roadSections({{75,-100},{75,100}},30); o.heights.assign(o.sections.size(),5); std::vector<RoadSurface> roads{r,o}; assert(!hazardousEdgeCrossing(r,t,{75,0},{75,70},5,1.8f,&roads,0)); r.heights.assign(r.sections.size(),1);assert(!hazardousRoadEdge(r,t,3,1));assert(!hazardousEdgeCrossing(r,t,{75,0},{75,70},1,1.8f));}
