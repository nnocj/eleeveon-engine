#include "eleeveon/engine/RoadRetaining.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t({});RoadSurface r;r.width=100;r.sections=roadSections({{0,0},{600,0}},30);r.heights.assign(r.sections.size(),5);std::vector<RoadSurface> roads{r};RetainingFace f;assert(retainingFace(r,t,2,1,f));Point2 m{(f.a.x+f.b.x)/2,(f.a.z+f.b.z)/2};Point2 a{m.x,m.z-10},b{m.x,m.z+10};assert(retainingCrossing(r,t,a,b,1,2,roads,0));assert(!retainingCrossing(r,t,a,b,6,2,roads,0));assert(!retainingCrossing(r,t,a,b,-3,1,roads,0));}
