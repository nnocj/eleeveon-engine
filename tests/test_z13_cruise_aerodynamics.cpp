#include "eleeveon/engine/IntercontinentalFlight.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
using namespace aviation_global;
int main(){
 assert(densityAt(11000)<densityAt(4500)&&densityAt(4500)<densityAt(0));
 assert(gravityAt(11000)<gravityAt(0));
 int trims=0,turns=0,stalls=0,recoveries=0;
 for(auto c:{Class::Passenger,Class::Cargo,Class::PrivateJet,Class::PrivateProp}){
  auto p=profile(c);auto spec=aeroSpec(c);double fuel=p.capacity, mass=spec.emptyMass+fuel;
  assert(stallSpeed(spec,mass,p.altitude,.43)>stallSpeed(spec,mass,p.altitude));
  assert(stallSpeed(spec,mass,p.altitude)>stallSpeed(spec,spec.emptyMass,p.altitude));
  AeroState a;auto run=[&](double v,double h,bool automatic,double turn=0,double climb=0,double throttle=0,double dt=1){return aeroStep(a,c,fuel,p.capacity,p.cruise,p.altitude,p.maxSpeed,p.burn,v,h,0,automatic,turn,climb,throttle,dt);};
  auto m=run(p.cruise,p.altitude,true);assert(!a.stall&&a.throttle>0&&a.throttle<1);assert(std::abs(a.load-1)<1e-9);assert(std::abs(a.thrust-a.drag)<1e-6);assert(std::abs(m.speed-p.cruise)<1e-8&&std::abs(m.vertical)<1e-8);assert(std::abs(m.burn-p.burn)<1e-8);++trims;
  auto straight=a;for(double dir:{-1.,1.}){a=straight;m=run(p.cruise,p.altitude,false,dir,0,0);assert(dir*a.bank>0&&dir*m.headingDelta>0&&std::abs(a.bank)<=.43);assert(a.load>1&&a.drag>straight.drag);++turns;}
  a={};double v=stallSpeed(spec,mass,p.altitude)*.8,h=p.altitude; m=run(v,h,false,0,0,-1);assert(a.stall&&a.load<1&&m.vertical<0);++stalls;
  v=m.speed;h+=m.vertical;for(int k=0;k<360;++k){m=run(v,h,true);v=m.speed;h+=m.vertical;assert(std::isfinite(v)&&std::isfinite(h)&&m.burn>=0);if(!a.stall&&v>=stallSpeed(spec,mass,h)*1.12&&std::abs(a.vertical)<2){++recoveries;break;}}
  a={};m=run(p.cruise,p.altitude,false,0,0,1);double throttle=a.throttle;assert(m.speed>p.cruise);m=run(m.speed,p.altitude,false,0,0,-1);assert(a.throttle<throttle);
  a={};m=run(p.maxSpeed+5,p.altitude,true);assert(a.overspeed&&a.throttle==0&&m.speed<p.maxSpeed+5);
 }
 assert(trims==4&&turns==8&&stalls==4&&recoveries==4);
 auto p=plan(0,1,Class::Passenger);Flight f;assert(f.begin(p));f.step(1);auto prior=f;f.automatic=false;assert(f.fuel==prior.fuel&&f.aero.throttle==prior.aero.throttle&&f.speed==prior.speed);f.step(1,{1,1,1});assert(f.aero.bank>0&&f.aero.vertical>0&&f.fuel<prior.fuel);f.automatic=true;f.step(10);assert(f.state==State::Cruise&&f.aero.ready);
 f.fuel=.01;double t=f.elapsed;f.step(1);assert(f.state==State::FuelExhausted&&f.fuel==0&&f.elapsed-t>0&&f.elapsed-t<1);
 std::cout<<trims<<" trim balances, "<<turns<<" banked turns, "<<stalls<<" stall descents, "<<recoveries<<" automatic stall recoveries; throttle, fuel, mode continuity and overspeed checks passed\n";
}
