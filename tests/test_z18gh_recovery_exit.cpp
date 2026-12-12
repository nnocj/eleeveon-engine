#include "eleeveon/engine/SurfaceFlightView.hpp"
#include <cassert>
#include <limits>
int main(){using namespace eleeveon::engine;using space::recoveryExitPosition;assert(recoveryExitPosition({3100,0,1600},true,false));assert(!recoveryExitPosition({3100,0,1600},false,false));assert(!recoveryExitPosition({3100,0,1600},true,true));assert(!recoveryExitPosition({-1,0,1600},true,false));assert(!recoveryExitPosition({3100,std::numeric_limits<double>::quiet_NaN(),1600},true,false));assert(!recoveryExitPosition({6000,0,1600},true,false));assert(region::metresToAtlas(3100)==31000);}
