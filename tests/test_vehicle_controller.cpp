#include "eleeveon/engine/VehicleController.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){DrivenVehicle v;v.design=vehicleDesign(VehicleKind::Sedan);v.motion.spec=v.design.physics;assert(driveStep(v,.1f,{1,0,0,false},0,[](auto){return true;}));assert(v.motion.z>0);float z=v.motion.z;assert(!driveStep(v,.1f,{1,0,0,false},0,[](auto){return false;}));assert(v.motion.z==z&&v.motion.speed==0);}
