#include "eleeveon/engine/PlanetaryGlobe.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
int main(){Planet p;Geo a{0,0,0};auto f=frame(p,a);auto c=globeProject(p,f,a);assert(std::abs(c.z-1)<1e-12);assert(globeProject(p,f,{0,pi,0}).z<0);auto b=atlasToGeo(p,4000,2000);assert(std::abs(surfaceDistance(p,a,b)-2000)<1e-8);auto r=renderRelative(p,a,b);assert(r.y<0&&std::abs(r.y-p.radius*(std::cos(2000./p.radius)-1))<1e-8);assert(norm(renderRelative(p,b,b))<1e-8);std::cout<<"Globe and relative-frame tests passed\n";}
