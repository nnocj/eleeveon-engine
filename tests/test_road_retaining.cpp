#include "eleeveon/engine/RoadRetaining.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t({});RoadSurface r;r.width=100;r.sections=roadSections({{0,0},{600,0}},30);r.heights.assign(r.sections.size(),5);RetainingFace f;assert(retainingFace(r,t,2,1,f));assert(f.topA==5&&f.baseA==0);assert(!retainingFace(r,t,0,1,f));assert(!tunnelCandidate(r,t,0,r.sections.size()-1));r.heights.assign(r.sections.size(),-10);assert(tunnelCandidate(r,t,0,r.sections.size()-1));assert(!retainingFace(r,t,2,1,f));assert(!tunnelCandidate(r,t,0,1));}
