#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <cstring>
using namespace eleeveon::engine::space;
int main(){Flight f; f.reset(); f.launched=true; f.stage=1; f.dry=3600; f.fuel=16000; f.p={f.planet.radius+200000,0,0}; f.v={0,0,circularSpeed(f.planet,200000)}; assert(f.startReturn()); f.fuel=0; f.recoveryGuide(); assert(!f.returning&&f.orbit); assert(std::strstr(f.returnStatus,"fuel")); f.fuel=16000; assert(f.startReturn()); for(int i=0;i<2000000&&!f.landed&&!f.failed&&f.returning;++i) f.step(.02); assert(f.landed&&!f.failed); assert(f.chute&&f.touchdownSpeed<8); assert(f.throttle==0); }
