#include "eleeveon/engine/VehicleController.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){DrivenVehicle v{};v.design=vehicleDesign(VehicleKind::Sedan);v.motion.indicator=-1;assert(v.motion.signalOn());driveStep(v,.6f,{0,1,0,false},0,[](auto){return true;});assert(!v.motion.signalOn()&&v.motion.brakeLamp==1);driveStep(v,.5f,{1,0,0,true},0,[](auto){return true;});assert(v.motion.signalOn()&&v.motion.reverseLamp&&v.motion.brakeLamp==0);for(int i=0;i<6;i++){auto d=vehicleDesign(static_cast<VehicleKind>(i));int n=0;for(auto b:d.boxes)n+=b.part==VehiclePart::Indicator;assert(n==4);}}
