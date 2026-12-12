#include "eleeveon/engine/VehiclePhysics.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){VehiclePhysics v;for(int i=0;i<120;++i)v.updateSuspension(.016f,{.2f,.2f,0,0},4);assert(std::abs(v.suspensionHeight-.1f)<.002f);assert(v.wheelOffset[0]==.2f&&v.wheelOffset[2]==0);for(int i=0;i<120;++i)v.updateSuspension(.016f,{},4);assert(std::abs(v.suspensionHeight)<.002f);v.updateSuspension(.1f,{10,-10,0,0},4);assert(v.wheelOffset[0]==.25f&&v.wheelOffset[1]==-.25f);}
