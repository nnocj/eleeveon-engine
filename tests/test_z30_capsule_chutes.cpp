#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(!safeMain(2400,1.,464.,-100));assert(!safeMain(2400,1.,100.,-20));assert(safeMain(2400,1.,50.,-20));Flight f;f.reset();f.launched=true;f.stage=1;f.dry=3600;f.fuel=16000;f.p={f.planet.radius+200000,0,0};f.v={0,0,circularSpeed(f.planet,200000)};assert(f.startReturn());for(int i=0;i<2000000&&!f.landed&&!f.failed;++i){f.step(.02);if(f.chute)assert(f.drogue); }assert(f.landed&&!f.failed&&f.chute&&f.touchdownSpeed<8);assert(f.recoveryArea()>4900);}
