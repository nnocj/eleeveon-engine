#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
static void capture(Flight& f){
 double initial=f.fuel;assert(f.startReturn());assert(f.deorbit.valid&&f.deorbit.fuel<initial);
 bool burn=false,closing=false,approach=false;
 for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i){auto prev=f.p;double fuel=f.fuel,boosterFuel=f.booster.fuel;f.step(.02);assert(norm(f.p-prev)<300.);assert(f.fuel>=0&&f.fuel<=fuel+1e-7);assert(f.booster.fuel<=boosterFuel+1e-7);burn|=!f.orbit&&f.activeFlow()>0;closing|=f.crewArms>0&&f.crewArms<.95;approach|=f.terminalEntry;}
 assert(f.landed&&!f.failed&&f.crewCaptured&&burn&&closing&&approach);assert(f.landingBurnSeconds>.5&&f.landingBurnFuel>0&&f.landingBurnPeakSink>f.touchdownSpeed);assert(f.crewArms>=.95&&f.touchdownSpeed<=2.&&f.fuel>0&&f.fuel<initial&&f.activeFlow()==0.);
 auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(recoveryRange(f.planet,f.p,f.time,f.destination())<=2.);assert(std::abs(q.y-recoveryGround(crewCaptureTower.x,crewCaptureTower.z)-crewCaptureHeight)<.01);assert(f.airSpeed()<.01);
 std::cout<<"Crew capture speed "<<f.touchdownSpeed<<" m/s, remaining fuel "<<f.fuel<<" kg, arms "<<f.crewArms<<'\n';
}
int main(){
 assert(vehicles.size()==9&&validVehicle(reusableStarship));assert(recoveryLand(crewCaptureTower.x,crewCaptureTower.z));assert(recoveryFacilityClearance(crewCaptureTower.x,crewCaptureTower.z));assert(std::hypot(crewCaptureTower.x-boosterLandingSite.x,crewCaptureTower.z-boosterLandingSite.z)>100.);
 Flight f;assert(f.selectVehicle(reusableStarship));assert(f.towerRecovery()&&f.recoveryProfile().booster==RecoveryMode::TowerCapture);
 f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;
 for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&f.separated&&!f.failed);capture(f);assert(f.booster.state==StageRecovery::Captured&&f.booster.arms>=.95&&f.booster.fuel>0);auto b=surfaceFlightPosition(f.planet,f.booster.p,f.separationTime+f.booster.elapsed);assert(std::hypot(b.x-boosterLandingSite.x,b.z-boosterLandingSite.z)<2.);
 for(double phase:{.7,4.45}){Flight g;assert(g.selectVehicle(reusableStarship));g.stage=1;g.launched=g.orbit=true;g.dry=g.stageSpec(1).dry+vehicles[g.vehicle].payload;g.fuel=20000.;g.throttle=0;g.time=1100;double r=g.planet.radius+200000,c=circularSpeed(g.planet,200000);g.p={r*std::cos(phase),0,r*std::sin(phase)};g.v={-c*std::sin(phase),0,c*std::cos(phase)};capture(g);}
 Flight bad;bad.selectVehicle(reusableStarship);bad.stage=1;bad.dry=bad.stageSpec(1).dry+vehicles[bad.vehicle].payload;bad.launched=bad.orbit=true;bad.fuel=1.;bad.throttle=0;bad.p={bad.planet.radius+200000,0,0};bad.v={0,0,circularSpeed(bad.planet,200000)};auto old=bad.p;assert(!bad.startReturn()&&!bad.returning&&bad.orbit&&bad.fuel==1&&norm(bad.p-old)==0);
 // Contact without pre-closed arms is not capture, even at the target and low speed.
 Flight unsafe;unsafe.selectVehicle(reusableStarship);unsafe.stage=1;unsafe.dry=unsafe.stageSpec(1).dry+vehicles[unsafe.vehicle].payload;unsafe.launched=unsafe.returning=true;unsafe.fuel=0.;unsafe.p=position(unsafe.planet,atlasToGeo(unsafe.planet,crewCaptureTower.x,crewCaptureTower.z,recoveryGround(crewCaptureTower.x,crewCaptureTower.z)+crewCaptureHeight+.005));unsafe.v=rotatingAirVelocity(unsafe.planet,unsafe.p)-unsafe.p*(1/norm(unsafe.p));unsafe.step(.02);assert(unsafe.failed&&!unsafe.crewCaptured&&!unsafe.landed);
}
