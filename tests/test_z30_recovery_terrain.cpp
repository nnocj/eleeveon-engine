#include "eleeveon/engine/RecoveryTerrain.hpp"
#include <cassert>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){assert(recoveryLand(3100,1600));assert(!recoveryLand(-100,1600));assert(!recoveryLand(2000,100));assert(recoveryGround(3100,1600)==recoveryGround(3100,1600));assert(recoveryGridStep(2400)<recoveryGridStep(10000));assert(surfaceFlightVisible({3100,2400,1600},true,false));assert(!surfaceFlightVisible({3100,2400,1600},false,false));}
