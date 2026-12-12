#include "eleeveon/engine/SurfaceSurvey.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int b=0;b<bodyCount;++b){auto s=surveySurface(b,0,0);assert(s.solid==celestial[b].solid);if(s.solid)assert(s.gravity>0);}assert(!surveySurface(-1,0,0).solid);assert(!surveySurface(2,NAN,0).solid);auto moon=surveySurface(7,0,0);assert(moon.pressure==0);assert(!suitSuitable(0,moon));assert(suitSuitable(3,moon));assert(!suitSuitable(5,surveySurface(1,0,0)));assert(!suitSuitable(5,surveySurface(4,0,0)));assert(suitSuitable(4,{true,1,0,150,0}));}
