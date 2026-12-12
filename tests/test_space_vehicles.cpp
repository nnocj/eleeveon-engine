#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;for(int i=0;i<int(vehicles.size());++i){assert(f.selectVehicle(i));assert(f.vehicle==i);assert(f.fuel==f.stageSpec(0).propellant);assert(f.dry>vehicles[i].payload);f.launched=true;assert(!f.selectVehicle(0));f.step(.02);assert(!f.failed);f.reset();assert(f.vehicle==i);}assert(!f.selectVehicle(int(vehicles.size())));assert(burnFuel(1000,0,4000)==0);assert(burnFuel(1000,4000,4000)>630);}
