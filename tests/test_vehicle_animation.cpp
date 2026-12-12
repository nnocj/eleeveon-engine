#include "eleeveon/engine/VehiclePhysics.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){VehiclePhysics v;for(int i=0;i<100;++i)v.step(.02f,{1,0,1,false});assert(v.wheelTravel>0);assert(v.steeringAngle>0);assert(v.bodyRoll<0);assert(v.bodyPitch>0);for(int i=0;i<200;++i)v.step(.02f,{0,1,0,false});assert(v.speed==0);assert(std::abs(v.steeringAngle)<.001f);VehiclePhysics r; r.step(.2f,{1,0,0,true});assert(r.wheelTravel<0);}
