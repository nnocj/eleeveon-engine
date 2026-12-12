#include "eleeveon/engine/Terrain.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
int main(){Terrain t({{{11000,33000},{16000,33000},{16000,38000},{11000,38000}}});assert(t.height({13500,35000})>60);assert(t.height({0,0})==0);assert(t.height({11001,35000})<.01f);assert(t.height({13500,35000})==t.height({13500,35000}));auto p=t.point({13500,35000},4);assert(p.x==1350&&p.z==3500&&p.y>64);std::cout<<"Terrain checks passed\n";}
