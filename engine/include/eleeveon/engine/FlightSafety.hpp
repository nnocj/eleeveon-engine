#pragma once
#include "IntercontinentalArrival.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Conservative diversion screening. A reachable airport is not a landing clearance.
struct Diversion {int airport=-1;double distance=0,fuelNeeded=0;bool glideOnly=false;};
inline Diversion nearestDiversion(const Flight& f){
 Diversion best; if(!f.airborne()&&f.state!=State::ArrivalHold)return best;
 auto p=profile(f.route.type);bool glide=!f.aero.engineEnabled||f.fuel<=0;auto aa=airports();
 for(int i=0;i<int(aa.size());++i){auto a=aa[i];if(a.runway<p.runway)continue;double d=global::distance(f.location,a.location);double needed=(d/p.cruise+1800)*p.burn+f.reserveFuel();
  if(glide){if(d>f.glideRange()*.65||f.location.alt<a.location.alt+300)continue;}
  else if(f.fuel<needed||f.location.alt<a.location.alt+300)continue;
  bool clear=true;for(int k=0;k<=128;++k){double u=k/128.;auto g=global::interpolate(f.location,a.location,u);double height=glide?f.location.alt+(a.location.alt+300-f.location.alt)*u:f.location.alt;if(height<Flight::surface(g)+150){clear=false;break;}}
  if(clear&&(best.airport<0||d<best.distance))best={i,d,glide?0:needed,glide};
 }return best;
}
inline bool requestDiversion(Flight& f,RunwayArrival& arrival){
 // Do not cancel an active landing or move a parked aircraft.
 if(!f.airborne())return false;auto choice=nearestDiversion(f);if(choice.airport<0)return false;
 f.route.to=choice.airport;f.route.destination=airports()[choice.airport].location;f.automatic=true;f.aero.directPitch=false;arrival={};return true;
}
inline bool requestGoAround(Flight& f,RunwayArrival& arrival){
 if(f.state!=State::ArrivalHold||!f.aero.engineEnabled||f.fuel<180*profile(f.route.type).burn)return false;
 if(arrival.phase!=RunwayArrival::Phase::Reposition&&arrival.phase!=RunwayArrival::Phase::Final&&arrival.phase!=RunwayArrival::Phase::Rejected)return false;
 double ground=Flight::surface(f.location);if(f.location.alt<ground+300)return false;
 double mass=aeroSpec(f.route.type).emptyMass+f.fuel;
 if(f.speed<1.15*stallSpeed(aeroSpec(f.route.type),mass,f.location.alt))return false;
 // The existing guided final has no free-flight attitude history. Seed the
 // flight path from its actual approach slope, retaining fuel and coordinates.
 AeroState a{};a.gamma=arrival.phase==RunwayArrival::Phase::Final?-std::atan(flareSlope(std::max(0.,arrival.length-arrival.progress))):0;
 f.aero=a;f.automatic=true;f.state=State::Cruise;
 f.recoveryAltitude=std::max(f.location.alt+600.,ground+2000.);arrival={};return true;
}
// Only accept an actual contact on a verified runway, with sufficient remaining
// pavement and acceptable measured contact energy. No engine thrust, taxi or
// automatic disembarkation after an emergency stop.
inline bool assessEmergencyRunway(Flight& f,RunwayArrival& a){
 if(f.state!=State::ForcedContact||!f.emergencyContact||f.contactSink>2.||f.contactSink<0||std::abs(f.aero.bank)>5*pi/180)return false;
 double mass=aeroSpec(f.route.type).emptyMass+f.fuel;
 double minSpeed=configuredStall(f.route.type,mass,f.location.alt,f.aero.flap)*.85;
 double maxSpeed=approachSpeed(f.route.type,f.fuel,f.location.alt,0)*1.15;
 if(f.speed<minSpeed||f.speed>maxSpeed)return false;
 for(int i=0;i<airportCount;++i){if(!RunwayArrival::onRunway(i,f.location)||std::abs(f.location.alt-airports()[i].location.alt)>1.)continue;
  double north=std::abs(wrap(f.heading)),south=std::abs(wrap(f.heading-pi));if(std::min(north,south)>3*pi/180)continue;
  double stop=stoppingDistance(f.route.type,f.fuel,f.location.alt,f.speed);bool clear=true;
  for(int k=0;k<=128;++k)if(!RunwayArrival::onRunway(i,advance(f.location,f.heading,(stop+30)*k/128.))){clear=false;break;}
  if(!clear)continue;
  a={};a.phase=RunwayArrival::Phase::Rollout;a.airport=i;a.touch=f.location;a.direction=south<north?1:-1;a.emergencyRollout=true;a.emergencyHeading=f.heading;a.touchdownSink=f.contactSink;
  f.route.to=i;f.route.destination=airports()[i].location;f.state=State::ArrivalHold;return true;
 }return false;
}

}
