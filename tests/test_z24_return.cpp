#include "Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f; f.reset(); f.launched=true; f.p={f.planet.radius+200000,0,0}; f.v={0,0,circularSpeed(f.planet,200000)}; f.stage=1; f.fuel=10000; f.dry=4000; f.pitch=pi/2; f.yaw=pi/2; assert(std::abs(f.thrustDirection().y)>0.99); f.pitch=-pi/2; f.yaw=0; assert(dot(f.thrustDirection(),f.v)<0); assert(f.startReturn()); double before=f.periapsis(); for(int i=0;i<100;i++)f.step(.02); assert(f.periapsis()<before); assert(f.returning); }
