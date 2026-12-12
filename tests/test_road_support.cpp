#include "eleeveon/engine/RoadEngineering.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface a,b;a.sections=roadSections({{0,0},{240,0}});a.width=40;a.heights.assign(a.sections.size(),10);b.sections=roadSections({{120,-100},{120,100}});b.width=40;b.heights.assign(b.sections.size(),0);std::vector<RoadSurface> roads{a,b};assert(!roadSupportAllowed(roads,0,4,0));assert(roadSupportAllowed(roads,0,1,0));assert(!roadSupportAllowed(roads,0,1,9));assert(!roadBarrierSegment(a,1));assert(roadBarrierSegment(a,4));assert(!roadBarrierSegment(a,8));}
