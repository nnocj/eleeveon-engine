#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.selectVehicle(1);assert(f.runwayRecovery());assert(f.recoveryCapable());assert(f.recoveryArea()==45);f.returning=true;f.p={f.planet.radius+3000,0,0};f.recoveryGuide();assert(!f.chute&&!f.drogue);auto l=shuttleLift({1,0,0},{-20,0,200},1,10000,45,4.5,3000,9.8);assert(l.x>0);assert(std::abs(dot(l,{-20,0,200}))<1e-8);assert(norm(shuttleLift({1,0,0},{0,0,200},0,10000,45,4.5,3000,9.8))==0);f.selectVehicle(0);assert(!f.runwayRecovery());}
