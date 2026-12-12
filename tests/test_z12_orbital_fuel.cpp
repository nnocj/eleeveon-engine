#ifdef NDEBUG
#undef NDEBUG
#endif
#include "OrbitalFuelTender.hpp"
#include "UniversalNavigationModel.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::space;
static Flight parked(int vehicle,double fuel=0.){
 Flight f;f.vehicle=vehicle;f.stage=1;f.dry=f.stageSpec(1).dry+vehicles[vehicle].payload;f.fuel=fuel;f.orbit=f.launched=true;f.throttle=0;
 f.p={f.planet.radius+200000.,0,0};f.v={0,0,circularSpeed(f.planet,200000.)};return f;
}
static void service(OrbitalFuelTender& tender,Flight& f,const Transfer& t,const TransferExecution& e){
 double initial=f.fuel;int body=OrbitalFuelTender::location(f,t,e);assert(body>=0);double inventory=tender.stock[body];
 const auto pos=f.p,velocity=f.v;assert(tender.request(f,t,e));assert(!tender.request(f,t,e));bool connected=false;
 for(int i=0;i<5000&&tender.active();++i){auto phase=tender.phase;double before=f.fuel;double range=tender.range;tender.step(f,t,e,.1);assert(std::abs(tender.range-range)<=.400001);assert(f.fuel>=before&&f.fuel<=f.stageSpec(1).propellant+1e-6);if(phase!=OrbitalFuelTender::Phase::Connected)assert(before==f.fuel);connected|=phase==OrbitalFuelTender::Phase::Connected;}
 assert(connected&&tender.phase==OrbitalFuelTender::Phase::Complete);assert(norm(f.p-pos)==0&&norm(f.v-velocity)==0);assert(std::abs(inventory-tender.stock[body]-(f.fuel-initial))<1e-5);assert(std::abs(tender.delivered-(f.fuel-initial))<1e-5);
}
int main(){
 Flight low=parked(0);Transfer t;TransferExecution e;OrbitalFuelTender depot;
 auto plan=outboundPreview(1,low,0);assert(plan.valid&&!plan.affordable&&minimumTransferFuel(plan,low)<low.stageSpec(1).propellant);
 assert(!e.begin(t,1,low,0));auto noFuel=low;noFuel.throttle=.1;assert(!depot.request(noFuel,t,e));noFuel=low;noFuel.returning=true;assert(!depot.request(noFuel,t,e));
 noFuel=low;noFuel.p={low.planet.radius+1000.,0,0};assert(!depot.request(noFuel,t,e));
 depot.stock[2]=1350;service(depot,low,t,e);assert(low.fuel==1350&&depot.stock[2]<1e-6&&!depot.request(low,t,e));
 depot.stock[2]=500000;service(depot,low,t,e);assert(low.fuel==low.stageSpec(1).propellant);
 assert(outboundPreview(1,low,0).affordable);assert(!outboundPreview(4,low,0).affordable);
 for(double d:{0.,12.,30.,145.})assert(std::abs(norm(systemMoonPosition(d,t,e)-systemPlanetPosition(2,d))-2.8)<1e-10);
 for(int vehicle:{3,5})for(int target=0;target<bodyCount;++target){if(target==homeBody)continue;
  Flight f=parked(vehicle);Transfer journey;TransferExecution mission;OrbitalFuelTender supply;
  service(supply,f,journey,mission);double fuel=f.fuel;auto p=outboundPreview(target,f,12.*86400.);assert(p.valid&&p.affordable);
  assert(mission.begin(journey,target,f,12.*86400.));assert(!supply.request(f,journey,mission));
  double days=12.;const double epoch=mission.trajectory.epoch;auto duration=journey.duration;
  double used=mission.step(journey,f,mission.waiting+duration*.35);days+=used/86400.;
  auto marker=systemCraftPosition(f,days,journey,mission);assert(norm(marker-mapPathPoint(journey,mission,days,journey.progress(),false))<1e-8);
  auto start=mapPathPoint(journey,mission,days,0,false),end=mapPathPoint(journey,mission,days,1,false);assert(norm(marker-start)>.01&&norm(marker-end)>.01);
  used=mission.step(journey,f,duration);days+=used/86400.;assert(journey.arrived&&mission.captured&&mission.parking.body==target);
  assert(f.fuel<fuel&&std::abs(fuel-f.fuel-mission.plan.fuelRequired)<1e-5);
  if(target==7){assert(norm(systemCraftPosition(f,days,journey,mission)-systemMoonPosition(days,journey,mission))<.03);}
  else{assert(norm(stellarMapPoint(mission.trajectory.position)-systemPlanetPosition(target,(epoch+duration)/86400.))<1e-8);}
  service(supply,f,journey,mission);fuel=f.fuel;
  assert(mission.beginReturn(journey,f,days*86400.));assert(!supply.request(f,journey,mission));
  used=mission.step(journey,f,mission.waiting+journey.duration+1.);assert(journey.arrived&&mission.captured);assert(std::abs(fuel-f.fuel-mission.plan.fuelRequired)<1e-5);
  assert(mission.finishReturn(journey,f));assert(f.orbit&&!journey.active&&!journey.arrived&&!f.failed);assert(std::abs(f.periapsis()-200000.)<.01);assert(std::abs(f.apoapsis()-200000.)<.01);
  std::cout<<vehicle<<" -> "<<target<<" -> home orbit: "<<f.fuel<<" kg; "<<f.returnStatus<<'\n';
 }
 Flight f=parked(1);OrbitalFuelTender aborted;assert(aborted.request(f,t,e));f.returning=true;aborted.step(f,t,e,.1);assert(aborted.phase==OrbitalFuelTender::Phase::Aborted&&f.fuel==0);
}
