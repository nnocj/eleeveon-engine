#include "eleeveon/engine/TerminalService.hpp"
#include "eleeveon/engine/RecoveryInteraction.hpp"
#include <cassert>
#include <limits>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
static Flight parked(int vehicle){Flight f;assert(f.selectVehicle(vehicle));f.stage=1;f.separated=f.launched=f.returning=f.landed=true;f.fuel=3100;f.shield=.61;f.time=1234.;f.p=planet::rotateToInertial(f.planet,planet::position(f.planet,planet::atlasToGeo(f.planet,aerospaceStandX,aerospaceStandZ,aerospaceRunwayElevation)),-f.time);f.v=planet::rotatingAirVelocity(f.planet,f.p);f.booster.fuel=1200;return f;}
int main(){
 for(int vehicle:{1,7}){
  auto f=parked(vehicle);TerminalService service;auto pos=f.p,vel=f.v;auto time=f.time;double mass=f.fuel,stock=service.stock;
  assert(!service.request(f,false));assert(service.request(f,true));assert(!service.request(f,true));
  service.update(f,true,std::numeric_limits<double>::quiet_NaN());assert(service.elapsed==0);
  for(int i=0;i<32;++i)service.update(f,true,.25);assert(service.phase==TerminalService::Phase::Maintenance&&f.fuel==mass&&f.shield==.61);
  for(int i=0;i<48;++i)service.update(f,true,.25);assert(service.phase==TerminalService::Phase::Refuelling&&f.shield==1.&&f.fuel==mass);
  for(int i=0;i<1000&&service.busy();++i){double before=f.fuel;service.update(f,true,.25);assert(f.fuel-before<=300.00001);assert(std::abs((f.fuel-mass)-(stock-service.stock))<1e-6);assert(planet::norm(f.p-pos)==0&&planet::norm(f.v-vel)==0&&f.time==time&&f.booster.fuel==1200);}
  assert(service.phase==TerminalService::Phase::Ready&&f.fuel==f.stageSpec(1).propellant&&service.completed==1&&f.vehicle==vehicle&&f.landed);
  auto remaining=service.stock;service.clearMission();assert(service.stock==remaining&&service.completed==1&&service.phase==TerminalService::Phase::Idle);
 }
 auto f=parked(1);TerminalService empty;empty.stock=500;assert(empty.request(f,true));for(int i=0;i<100;++i)empty.update(f,true,.25);assert(empty.phase==TerminalService::Phase::SupplyRequired&&empty.stock==0&&f.fuel==3600);
 f=parked(1);TerminalService unsafe;assert(unsafe.request(f,true));f.landed=false;unsafe.update(f,true,.25);assert(unsafe.phase==TerminalService::Phase::Interrupted&&f.fuel==3100);
 f=parked(1);f.p=planet::position(f.planet,planet::atlasToGeo(f.planet,3100,1600,5));f.v=planet::rotatingAirVelocity(f.planet,f.p);assert(!TerminalService::eligible(f,true));
 f=parked(0);assert(!TerminalService::eligible(f,true));
 for(int i=0;i<=120;++i){double elapsed=i*.1;for(auto p:{terminalVan(elapsed),terminalCrew(elapsed,0),terminalCrew(elapsed,1),terminalTanker(elapsed/8.)}){double x=aerospaceStandX+p.x,z=aerospaceStandZ+p.z;assert(aerospacePavement(float(x),float(z)));assert(terminalBuildingClear(x,z));assert(landFootprint({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))},12,12,worldCoasts()));assert(x<aerospaceRunwayX-aerospaceRunwayWidth/2);}}
 // Integrate a real launch, orbit, deorbit, runway touchdown, taxi and service.
 Flight mission;assert(mission.selectVehicle(1));mission.p=planet::position(mission.planet,planet::atlasToGeo(mission.planet,3100,1600,5));mission.v=planet::rotatingAirVelocity(mission.planet,mission.p);mission.launched=mission.automatic=true;
 for(int i=0;i<100000&&!mission.orbit&&!mission.failed&&mission.automatic;++i)mission.step(.02);assert(mission.orbit&&!mission.failed&&mission.startReturn());
 for(int i=0;i<1600000&&!mission.failed&&!mission.landed&&mission.returning;++i)mission.step(.02);assert(mission.landed&&!mission.failed);
 TerminalService turnaround;auto before=mission.p;double booster=mission.booster.fuel;assert(turnaround.request(mission,true));for(int i=0;i<1000&&turnaround.busy();++i)turnaround.update(mission,true,.25);
 assert(turnaround.phase==TerminalService::Phase::Ready&&mission.fuel==mission.stageSpec(1).propellant&&mission.booster.fuel==booster&&planet::norm(mission.p-before)==0);
 std::cout<<"Terminal turnaround: 2 vehicle types, fuel conservation, safety interlocks, depot exhaustion and apron geometry passed\n";
}
