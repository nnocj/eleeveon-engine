#include "eleeveon/engine/VehicleGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int i=0;i<6;++i){auto v=vehicleDesign(static_cast<VehicleKind>(i));assert(v.width>0&&v.length>0&&v.height>0&&v.seats>=2);assert(v.wheels.size()==(i==5?2:4));int mirrors=0,head=0,tail=0;for(auto b:v.boxes){assert(b.w>0&&b.h>0&&b.d>0);mirrors+=b.part==VehiclePart::Mirror;head+=b.part==VehiclePart::Headlight;tail+=b.part==VehiclePart::TailLight;}assert(mirrors==2&&head>=1&&tail>=1);for(auto w:v.wheels)assert(w.radius>0&&w.y==w.radius);assert(v.physics.wheelbase<v.length);}assert(vehicleDesign(VehicleKind::Bus).seats>vehicleDesign(VehicleKind::Sedan).seats);}
