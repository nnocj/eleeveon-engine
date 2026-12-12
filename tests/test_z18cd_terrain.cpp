#include "eleeveon/engine/SurfaceTerrain.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int b=0;b<8;++b)for(int x=-120;x<=120;x+=4)for(int z=-120;z<=120;z+=4){auto h=localRelief(b,x,z);assert(std::isfinite(h));assert(h==localRelief(b,x,z));assert(std::abs(h)<30);}assert(terrainShade(0,0)==.8);assert(terrainShade(1,1)<terrainShade(0,0));assert(localRelief(3,20,20)!=localRelief(2,20,20));}
