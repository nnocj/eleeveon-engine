#pragma once
#include "FacilityLayout.hpp"
#include <algorithm>
namespace eleeveon::engine {
// One scheduled aircraft owns the movement area at a time. Other aircraft wait at stands.
enum class AirportPhase { Parked, Pushback, Taxi, HoldShort, Runway, Circuit, ArrivalTaxi };
struct AirportOperation { AirportFlight pose; AirportPhase phase; bool runwayReserved; float pitch=0, roll=0; };
inline AirportOperation airportOperation(double seconds,int aircraft){
 constexpr double cycle=900, slot=450;
 double t=std::fmod(seconds-aircraft*slot,cycle); if(t<0)t+=cycle;
 const float x=runwayX,z=runwayZ,stand=z+(aircraft==0?-64.f:64.f);
 struct Node {double t;float x,z;AirportPhase phase;};
 const Node route[]={{0,x-62,stand,AirportPhase::Parked},{10,x-62,stand,AirportPhase::Pushback},{20,x-35,stand,AirportPhase::Taxi},{80,x-35,northExit,AirportPhase::HoldShort},{90,x-35,northExit,AirportPhase::Runway},{98,x,northExit,AirportPhase::Runway},{102,x,runwayNorth+40,AirportPhase::Circuit}};
 auto segment=[&](const Node& a,const Node& b){float u=float((t-a.t)/(b.t-a.t));return AirportOperation{{a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u,0,std::atan2(b.x-a.x,b.z-a.z)},a.phase,a.phase==AirportPhase::Runway};};
 for(unsigned i=1;i<sizeof(route)/sizeof(*route);++i)if(t<route[i].t)return segment(route[i-1],route[i]);
 // Smooth Hermite trajectory: positions and velocities match at every flight waypoint.
 struct FlightNode {double t; float x,z,h,vx,vz,vy;};
 const FlightNode flight[]={
 {102,x,runwayNorth+40,0,0,10,0},{118,x,runwayNorth+440,0,0,40,0},
 {126,x,runwayNorth+760,45,0,40,7},{146,x+480,z+850,160,40,0,0},
 {174,x+950,z,160,0,-42,0},{202,x+480,z-950,130,-40,0,-1},
 {222,x,runwayNorth-670,85,0,35,-3},{240,x,runwayNorth-120,12,0,35,-3},
 {246,x,touchdownZ,0,0,35,0},{266,x,southExit,0,0,4,0}};
 for(unsigned i=1;i<sizeof(flight)/sizeof(*flight);++i)if(t<flight[i].t){
 auto a=flight[i-1],b=flight[i];float d=float(b.t-a.t),u=float((t-a.t)/d),u2=u*u,u3=u2*u;
 auto pos=[&](float p,float q,float v,float w){return (2*u3-3*u2+1)*p+(u3-2*u2+u)*d*v+(-2*u3+3*u2)*q+(u3-u2)*d*w;};
 auto vel=[&](float p,float q,float v,float w){return ((6*u2-6*u)*p+(-6*u2+6*u)*q)/d+(3*u2-4*u+1)*v+(3*u2-2*u)*w;};
 float vx=vel(a.x,b.x,a.vx,b.vx),vz=vel(a.z,b.z,a.vz,b.vz),vy=vel(a.h,b.h,a.vy,b.vy);
 float h=std::max(0.f,pos(a.h,b.h,a.vy,b.vy));
 return {{pos(a.x,b.x,a.vx,b.vx),pos(a.z,b.z,a.vz,b.vz),h,std::atan2(vx,vz)},AirportPhase::Circuit,true,std::atan2(vy,std::hypot(vx,vz)),0};
 }
 const Node arrival[]={{266,x,southExit,AirportPhase::Runway},{276,x-35,southExit,AirportPhase::ArrivalTaxi},{336,x-35,stand,AirportPhase::ArrivalTaxi},{346,x-62,stand,AirportPhase::Parked}};
 // Arrival clears the taxiway before the next departure slot.
 for(unsigned i=1;i<sizeof(arrival)/sizeof(*arrival);++i)if(t<arrival[i].t)return segment(arrival[i-1],arrival[i]);
 return {{x-62,stand,0,1.5707963f},AirportPhase::Parked,false};
}
}
