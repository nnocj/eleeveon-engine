#include "CelestialPopulation.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(unsigned i=0;i<asteroidCount;++i){auto b=asteroid(i);auto p=minorPosition(b,1234567);double r=std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);assert(std::isfinite(r));assert(r>=b.axis*(1-b.ecc)-1&&r<=b.axis*(1+b.ecc)+1);assert(b.axis==asteroid(i).axis);}for(unsigned i=0;i<cometCount;++i){auto b=comet(i);auto p=minorPosition(b,0);assert(std::isfinite(p.x));assert(b.ecc<1);}for(unsigned i=0;i<moonCount;++i){auto b=moon(i);assert(b.parent>=4&&b.parent<=6);assert(b.axis*(1-b.ecc)>celestial[b.parent].radius);}}
