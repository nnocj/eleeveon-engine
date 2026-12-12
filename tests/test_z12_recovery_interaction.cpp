#include "eleeveon/engine/RecoveryInteraction.hpp"
#include "eleeveon/engine/Controls.hpp"
#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <limits>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){
 auto walkable=[](Point2 p){return validSavedPosition(p)&&landFootprint(p,8,8,worldCoasts());};
 assert(validSavedPosition({55300,29000}));
 assert(!validSavedPosition({float(region::sideAtlasUnits()),29000}));
 assert(!validSavedPosition({std::numeric_limits<float>::quiet_NaN(),29000}));
 planet::Vec parked{aerospaceStandX,aerospaceRunwayElevation,aerospaceStandZ};
 for(double heading:{0.,planet::pi/2,-planet::pi/2,planet::pi}){
  auto p=safeRecoveryExit(parked,true,false,true,heading,walkable);assert(p);
  assert(std::hypot(p->x-parked.x,p->z-parked.z)>=8.99);
  assert(terminalBuildingClear(p->x,p->z));assert(walkable({float(region::metresToAtlas(p->x)),float(region::metresToAtlas(p->z))}));
  assert(!(std::abs(p->x-parked.x)<4&&p->z>parked.z&&p->z<parked.z+12));
 }
 assert(!safeRecoveryExit(parked,false,false,true,0.,walkable));
 assert(!safeRecoveryExit(parked,true,true,true,0.,walkable));
 assert(!safeRecoveryExit(parked,true,false,true,0.,[](Point2){return false;}));
 assert(!safeRecoveryExit({-500,0,2000},true,false,false,0.,walkable));
 assert(!safeRecoveryExit({2000,0,0},true,false,false,0.,walkable));
 assert(parkedInteraction(true,true,false,false));assert(!parkedInteraction(true,false,false,false));assert(!parkedInteraction(true,true,true,false));assert(!parkedInteraction(true,true,false,true));
 assert(localSurfaceInterface(parked,true,false,false,false));assert(!localSurfaceInterface(parked,true,true,false,false));assert(!localSurfaceInterface(parked,true,false,true,false));assert(!localSurfaceInterface(parked,true,false,false,true));assert(!localSurfaceInterface({5530,200000,2900},true,false,false,false));
 assert(spaceControlPage(4,-1)==16);assert(spaceControlPage(16,1)==4);assert(spaceControlPage(15,1,true)==15);
 for(int page=4,i=0;i<7;++i,page=spaceControlPage(page,1))assert((page>=4&&page<=9)||page==16);
 // Verify real parked coordinates from the runway taxi simulation use the expanded atlas.
 Flight f;f.selectVehicle(1);f.launched=true;f.returning=true;f.shuttleTaxi=true;f.taxiLeg=3;
 f.p=planet::position(f.planet,planet::atlasToGeo(f.planet,aerospaceStandX+2,aerospaceStandZ,aerospaceRunwayElevation));f.v=planet::rotatingAirVelocity(f.planet,f.p);
 for(int i=0;i<1000&&!f.landed;++i)f.step(.02);assert(f.landed&&!f.failed);
 auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::hypot(q.x-aerospaceStandX,q.z-aerospaceStandZ)<.001);
 assert(safeRecoveryExit(q,true,false,true,f.groundHeading,walkable));
}
