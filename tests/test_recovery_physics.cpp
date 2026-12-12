#include "eleeveon/engine/RecoveryPhysics.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine::space;assert(safeChute(1000,1,100,-20));assert(!safeChute(4000,1,100,-20));assert(!safeChute(1000,2,190,-20));assert(!safeChute(1000,1,100,20));assert(!safeChute(-1,1,100,-20));assert(recoveryPlasma(0)==0);assert(recoveryPlasma(40000)==1);assert(recoveryTerminalSpeed(3600,9.8,1.2,5000)<4);}
