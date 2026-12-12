#include "eleeveon/engine/OrbitalCamera.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Vec p{6371000,0,0};auto d=orbitalLocal(p,p+Vec{2,3,4});assert(std::abs(d.x-4)<1e-8);assert(std::abs(d.y-2)<1e-8);assert(std::abs(d.z+3)<1e-8);assert(nextOrbitalCamera(2)==3);assert(nextOrbitalCamera(6)==0);assert(std::abs(skyLongitude({0,0,1})-pi/2)<1e-8);}
