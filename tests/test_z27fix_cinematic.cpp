#include "eleeveon/engine/PhysicalOrbitCamera.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int m=0;m<7;++m){if(m==5)continue;for(double a:{0.,1200.,200000.,400000000.}){double d=cinematicChaseDistance(a,6371000,1.05,62,m);assert(d>=62&&d<103);assert(cinematicChaseDistance(a,6371000,12,62,m)<260);}}assert(cinematicChaseDistance(200000,6371000,12,120,5)>19000000);}
