#include "eleeveon/engine/FlightSafety.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;using namespace eleeveon::engine::planet;using namespace aviation_global;
int main(){int diversions=0,goarounds=0,contacts=0;
 for(auto c:{Class::Passenger,Class::Cargo,Class::PrivateJet,Class::PrivateProp}){
  auto p=c==Class::PrivateProp?plan(0,-1,c,advance(airports()[0].location,pi/2,100000)):plan(0,1,c);if(c==Class::PrivateJet)p=plan(0,-1,c,advance(airports()[0].location,pi/2,100000));
  Flight f;assert(f.begin(p));f.fuel=profile(c).capacity;f.location=advance(airports()[0].location,pi/2,20000);f.location.alt=profile(c).altitude;
  auto old=f.location;double fuel=f.fuel;RunwayArrival a;auto choice=nearestDiversion(f);assert(choice.airport==0&&!choice.glideOnly);assert(requestDiversion(f,a));assert(f.route.to==0&&f.fuel==fuel&&global::distance(f.location,old)<1e-6);++diversions;
  f.state=State::ArrivalHold;f.location.alt=profile(c).altitude;f.speed=profile(c).cruise;a.phase=RunwayArrival::Phase::Reposition;assert(requestGoAround(f,a));assert(f.airborne()&&f.recoveryAltitude>f.location.alt&&f.fuel==fuel&&global::distance(f.location,old)<1e-6);f.step(30);assert(f.location.alt>old.alt&&f.fuel<fuel);++goarounds;
  Flight e;assert(e.begin(p));e.location=airports()[0].location;e.location=advance(e.location,pi/2,100000);e.location.alt=Flight::surface(e.location)+200;e.heading=pi/2;e.automatic=true;e.fuel=0;double elapsed=e.elapsed;for(int i=0;i<300&&e.airborne();++i)e.step(2);assert(e.state==State::ForcedContact&&e.emergencyContact&&e.fuel==0&&e.elapsed>elapsed);assert(std::abs(e.location.alt-Flight::surface(e.location))<1e-6&&e.contactSpeed>0&&e.contactSink>0);++contacts;
 }
 Flight bad;assert(bad.begin(plan(0,1,Class::Passenger)));bad.state=State::ArrivalHold;bad.location.alt=Flight::surface(bad.location)+50;RunwayArrival r;r.phase=RunwayArrival::Phase::Final;assert(!requestGoAround(bad,r));bad.state=State::Cruise;bad.fuel=0;bad.location=advance(airports()[0].location,pi/2,2000000);bad.location.alt=500;assert(nearestDiversion(bad).airport<0);assert(!requestDiversion(bad,r));
 // Seed measured contact states to test the assessment and actual wheel rollout.
 // These are not full engine-out flare trajectories.
 for(auto c:{Class::Passenger,Class::Cargo,Class::PrivateJet,Class::PrivateProp}){
  Flight e;e.route.type=c;e.location=RunwayArrival::local(0,aerospaceRunwayX,aerospaceRunwayNorth+300);e.heading=pi;e.fuel=0;e.aero.engineEnabled=false;e.aero.flap=1;e.state=State::ForcedContact;e.emergencyContact=true;e.speed=e.contactSpeed=approachSpeed(c,0,e.location.alt,0);e.contactSink=.8;
  auto bad=e;bad.contactSink=4;RunwayArrival a;assert(!assessEmergencyRunway(bad,a));bad=e;bad.heading=pi/2;assert(!assessEmergencyRunway(bad,a));bad=e;bad.location=RunwayArrival::local(0,aerospaceRunwayX,aerospaceRunwaySouth-10);assert(!assessEmergencyRunway(bad,a));
  assert(assessEmergencyRunway(e,a));for(int k=0;k<100&&a.active();++k)a.step(e,1);assert(a.phase==RunwayArrival::Phase::EmergencyStopped&&e.speed==0&&e.fuel==0&&RunwayArrival::onRunway(0,e.location));
 }
 // Complete a real missed approach and second approach on a scheduled route.
 Flight retry;assert(retry.begin(plan(0,1,Class::Passenger)));for(int i=0;i<1000&&retry.airborne();++i)retry.step(240);RunwayArrival approach;assert(approach.begin(retry));for(int i=0;i<1000&&approach.phase==RunwayArrival::Phase::Reposition;++i)approach.step(retry,30);assert(approach.phase==RunwayArrival::Phase::Final);approach.step(retry,30);double priorFuel=retry.fuel;assert(requestGoAround(retry,approach));for(int i=0;i<1000&&retry.airborne();++i)retry.step(30);assert(retry.state==State::ArrivalHold&&retry.fuel<priorFuel);assert(approach.begin(retry));for(int i=0;i<1000&&approach.active();++i)approach.step(retry,30);assert(approach.phase==RunwayArrival::Phase::Parked&&retry.speed==0&&retry.fuel>=retry.reserveFuel());
 std::cout<<diversions<<" diversions, "<<goarounds<<" go-around climbs, "<<contacts<<" forced contacts; four emergency runway stops; complete missed-approach retry parked; unsafe requests rejected\n";
}
