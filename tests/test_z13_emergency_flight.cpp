#include "eleeveon/engine/IntercontinentalFlight.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
using namespace aviation_global;
int main(){
 int glides=0,direct=0;
 for(auto c:{Class::Passenger,Class::Cargo,Class::PrivateJet,Class::PrivateProp}){
  auto p=plan(0,-1,c,advance(airports()[0].location,pi/2,100000));
  if(c==Class::Passenger||c==Class::Cargo)p=plan(0,1,c);
  Flight f;assert(f.begin(p));f.step(1);auto fuel=f.fuel;auto location=f.location;
  assert(f.setEngine(false));assert(f.aero.thrust==0);f.step(30);assert(f.airborne());assert(f.fuel==fuel);assert(f.location.alt<location.alt);assert(global::distance(location,f.location)>0);assert(f.glideRange()>0);assert(f.aero.thrust==0);++glides;
  assert(f.setEngine(true));f.step(1);assert(f.aero.thrust>0&&f.fuel<fuel);
  Flight d;assert(d.begin(p));d.step(1);d.automatic=false;d.setDirectPitch(true);double pitch=d.aero.pitchCommand;d.step(.5,{0,1,0});assert(d.aero.pitchCommand>pitch&&d.aero.alpha>0);++direct;
  assert(!d.setFlaps(1));d.speed=profile(c).cruise*.7;assert(d.setFlaps(.5));assert(d.aero.flap==.5);assert(d.setFlaps(0));
  Flight e;assert(e.begin(p));e.fuel=.001;e.step(1);assert(e.state==State::FuelExhausted&&e.fuel==0);double t=e.elapsed;auto old=e.location;assert(!e.setEngine(true));e.step(30);assert(e.airborne()&&e.elapsed>t&&e.fuel==0&&e.location.alt<old.alt&&e.aero.thrust==0);
 }
 std::cout<<glides<<" engine-off glides and restarts, "<<direct<<" direct-pitch profiles, four fuel-exhaustion continuation and flap checks passed\n";
}
