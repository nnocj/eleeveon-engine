#include "eleeveon/engine/VegetationBounds.hpp"
#include "eleeveon/engine/ViewCulling.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int k=0;k<13;++k)for(unsigned seed=0;seed<100;++seed){auto p=makePlant(PlantKind(k),seed);auto r=vegetationRadius(p);assert(r>=p.height);for(auto c:p.crowns)assert(r>=std::sqrt(c.center.x*c.center.x+c.center.y*c.center.y+c.center.z*c.center.z)+c.radius);}
ViewCulling v({0,0,0},{0,0,1},{0,1,0},60,1.6f,false);assert(v.visible({0,0,10},2));assert(!v.visible({0,0,-20},2));assert(v.visible({0,0,-1},2));}
