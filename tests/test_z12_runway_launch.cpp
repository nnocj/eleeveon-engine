#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){
 Flight f;assert(f.selectVehicle(7));assert(f.prepareRunwayLaunch());auto ready=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::abs(ready.x-aerospaceRunwayX)<.01);assert(std::abs(ready.z-(aerospaceRunwayNorth+100))<.01);assert(f.airSpeed()<.001);
 f.launched=f.automatic=true;bool roll=false,climb=false,airborne=false;double prev=f.fuel;
 for(int i=0;i<100000&&!f.orbit&&!f.failed&&f.automatic;++i){auto pos=f.p;f.step(.02);assert(norm(f.p-pos)<200.);assert(f.fuel>=0);if(!f.separated)assert(f.fuel<=prev+1e-8);prev=f.fuel;
  if(f.runwayLaunch==Flight::RunwayRoll){roll=true;auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::abs(q.x-aerospaceRunwayX)<.01&&q.z>=aerospaceRunwayNorth&&q.z<aerospaceRunwaySouth);assert(std::abs(q.y-(aerospaceRunwayElevation+5))<.01);}
  if(f.runwayLaunch==Flight::RunwayClimb){climb=true;assert(f.launchRollSpeed>=135&&f.launchRollZ<aerospaceRunwaySouth-100);}
  airborne|=f.runwayLaunch==Flight::RunwayAirborne;
 }
 assert(roll&&climb&&airborne&&f.orbit&&!f.failed&&f.separated);assert(f.startReturn());bool touchdown=false,taxi=false;for(int i=0;i<1600000&&!f.failed&&!f.landed&&f.returning;++i){auto old=f.p;f.step(.02);assert(norm(f.p-old)<300.);touchdown|=f.shuttleRollout;taxi|=f.shuttleTaxi;}
 assert(f.landed&&!f.failed&&touchdown&&taxi);assert(f.booster.state==StageRecovery::Landed);auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::hypot(q.x-aerospaceStandX,q.z-aerospaceStandZ)<.01);
 std::cout<<"Runway roll, liftoff, orbital insertion, booster landing, runway return and terminal taxi passed\n";
 Flight rocket;rocket.selectVehicle(1);assert(!rocket.prepareRunwayLaunch()&&rocket.runwayLaunch==Flight::VerticalLaunch);
}
