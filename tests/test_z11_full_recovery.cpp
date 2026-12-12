#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
static void checkReturn(Flight& f){
 const double initialFuel=f.fuel;assert(f.startReturn());assert(f.deorbit.valid&&f.deorbit.miss<30000&&f.deorbit.fuel<initialFuel);
 bool coasting=false,airborne=false,overMap=false,contact=false,stopped=false,taxi=false;
 for(int i=0;i<1600000&&!f.failed&&!f.landed&&f.returning;++i){
  bool before=f.shuttleRollout;auto prev=f.p;double beforeTime=f.time;f.step(.02);assert(f.fuel>=0&&f.fuel<=initialFuel+1e-7);assert(f.time>=beforeTime);assert(norm(f.p-prev)<300.); // no teleport during return, rollout or taxi
  coasting|=f.planningCoast;airborne|=!f.orbit&&f.altitude()<85000;
  auto q=surfaceFlightPosition(f.planet,f.p,f.time);overMap|=region::inTarget({q.x,q.z})&&q.y<18000;
  if(!before&&f.shuttleRollout){contact=true;auto a=f.approach();assert(f.gearDeployed&&a.onRunway&&a.aligned);assert(f.touchdownSpeed<=f.recoveryProfile().touchdownLimit);assert(a.verticalSpeed>=-6.1);assert(a.remainingRunway>a.stoppingDistance);}
  if(f.shuttleTaxi){taxi=true;if(!stopped){assert(f.airSpeed()<.25);stopped=true;}assert(aerospacePavement(float(q.x),float(q.z)));}
 }
 auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(!f.failed&&f.landed&&airborne&&overMap&&contact&&stopped&&taxi);assert(std::hypot(q.x-aerospaceStandX,q.z-aerospaceStandZ)<.01);assert(std::abs(q.y-aerospaceRunwayElevation)<.01);assert(f.airSpeed()<.01);assert(f.fuel<initialFuel);assert(f.rolloutDistance>0&&f.rolloutDistance<aerospaceRunwayLength);
 std::cout<<vehicles[f.vehicle].name<<" parked; touchdown "<<f.touchdownSpeed<<" m/s, rollout "<<f.rolloutDistance<<" m, fuel "<<f.fuel<<" kg\n";
}
int main(){
 for(int vehicle:{1,7}){Flight f;assert(f.selectVehicle(vehicle));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;for(int i=0;i<100000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&!f.failed&&f.separated);checkReturn(f);assert(f.booster.state==StageRecovery::Landed&&f.booster.fuel>0);}
 for(double phase:{0.,.7,2.,4.45,5.5}){Flight f;f.selectVehicle(1);f.launched=f.orbit=true;f.stage=1;f.dry=11400;f.fuel=phase<1?1700:phase<4?5000:15000;f.time=1100;double r=f.planet.radius+200000,c=circularSpeed(f.planet,200000);f.p={r*std::cos(phase),0,r*std::sin(phase)};f.v={-c*std::sin(phase),0,c*std::cos(phase)};checkReturn(f);}
 Flight f;f.selectVehicle(1);f.launched=f.orbit=true;f.stage=1;f.dry=11400;f.fuel=1;f.p={f.planet.radius+200000,0,0};f.v={0,0,circularSpeed(f.planet,200000)};auto p=f.p,v=f.v;assert(!f.startReturn()&&!f.returning&&f.orbit&&f.fuel==1&&norm(f.p-p)==0&&norm(f.v-v)==0);
}
