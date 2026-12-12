#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int i=0;i<8;++i){Flight f;assert(f.selectVehicle(i));assert(f.activeRecoveryMode()==recoveryProfiles[i].crew);assert(int(f.capsuleRecovery())+int(f.runwayRecovery())+int(f.poweredRecovery())==1);if(!f.capsuleRecovery()){f.returning=true;f.p={f.planet.radius+1000,0,0};f.v={-30,0,0};f.recoveryGuide();assert(!f.chute&&!f.drogue);assert(f.recoveryArea()==recoveryProfiles[i].dragArea);}}}
