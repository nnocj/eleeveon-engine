#include "eleeveon/engine/VehicleGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int i=0;i<5;++i){auto v=vehicleDesign(static_cast<VehicleKind>(i));int dash=0,seats=0;for(auto b:v.boxes){dash+=b.part==VehiclePart::Dashboard;seats+=b.part==VehiclePart::Seat;assert(b.w>0&&b.h>0&&b.d>0);}assert(dash==1&&seats>=4);int doors=0,glass=0;for(auto b:v.boxes){doors+=b.part==VehiclePart::Door;glass+=b.part==VehiclePart::DoorGlass;}assert(doors==1&&glass==1);}assert(vehicleVisualRoll(-.16f,true)==.55f);assert(vehicleVisualRoll(.1f,false)==.1f);}
