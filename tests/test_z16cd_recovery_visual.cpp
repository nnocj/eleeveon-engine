#include "eleeveon/engine/RecoveryVisualState.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(recoveryVisualState(12000,0,10000,-100,false,false,false).glow==1);assert(recoveryVisualState(0,1.25,100,-8,true,false,false).canopy==.5);assert(recoveryVisualState(0,3,0,-8,true,false,false).canopy==1);assert(recoveryVisualState(100,3,0,0,true,true,false).glow==0);assert(recoveryVisualState(100,3,0,0,true,true,false).canopy==0);assert(recoveryVisualState(100,3,0,-8,true,false,true).canopy==0);}
