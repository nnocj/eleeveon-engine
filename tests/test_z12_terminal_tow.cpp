#include "eleeveon/engine/TerminalTow.hpp"
#include <cassert>
#include <iostream>
#include "eleeveon/engine/TrafficAI.hpp"
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){
 for(int vehicle:{1,7}){
  Flight f;assert(f.selectVehicle(vehicle));f.stage=1;f.separated=f.launched=f.returning=f.landed=true;f.fuel=f.stageSpec(1).propellant;f.shield=1.;f.time=1234.;f.p=planet::rotateToInertial(f.planet,planet::position(f.planet,planet::atlasToGeo(f.planet,aerospaceStandX,aerospaceStandZ,aerospaceRunwayElevation)),-f.time);f.v=planet::rotatingAirVelocity(f.planet,f.p);f.groundHeading=-planet::pi/2;f.booster.fuel=1200;
  TerminalService s;TerminalTow t;assert(!t.request(f,s,true,true));s.phase=TerminalService::Phase::Ready;assert(!t.request(f,s,false,true));assert(!t.request(f,s,true,false));assert(t.request(f,s,true,true));assert(!t.request(f,s,true,true));
  auto old=f.p;t.update(f,.1,[](TowPose){return false;});assert(t.phase==TerminalTow::Phase::Blocked&&planet::norm(f.p-old)==0);
  auto fuel=f.fuel;double time=f.time;int i=0;for(;i<6000&&t.active();++i){auto q=surfaceFlightPosition(f.planet,f.p,f.time);t.update(f,.1,[](TowPose){return true;});auto next=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::hypot(next.x-q.x,next.z-q.z)<=.201);assert(f.fuel==fuel&&f.booster.fuel==1200&&f.vehicle==vehicle&&f.landed&&f.returning);assert(towFootprint(terminalTowPose(t.distance)));}
  assert(t.staged()&&t.distance==towLength&&f.time>time&&f.airSpeed()<1e-6);auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::hypot(q.x-aerospaceStagingX,q.z-aerospaceStagingZ)<.01);assert(!t.request(f,s,true,true));
 }
 // Dedicated corridor may not be selected by ordinary traffic.
 RoadSurface from,to;from.sections={{{0,0},{0,1},0},{{100,0},{0,1},100}};to.sections={{{100,0},{0,1},0},{{200,0},{0,1},100}};from.heights=to.heights={3,3};TrafficAgent a;a.road=0;a.direction=1;a.vehicle.motion.heading=planet::pi/2;
 assert(trafficConnection(a,{from,to}).road==1);to.serviceOnly=true;assert(trafficConnection(a,{from,to}).score==-2);
 Flight mission;assert(mission.selectVehicle(1));mission.p=planet::position(mission.planet,planet::atlasToGeo(mission.planet,3100,1600,5));mission.v=planet::rotatingAirVelocity(mission.planet,mission.p);mission.launched=mission.automatic=true;
 for(int i=0;i<100000&&!mission.orbit&&!mission.failed&&mission.automatic;++i)mission.step(.02);assert(mission.orbit&&!mission.failed&&mission.startReturn());
 for(int i=0;i<1600000&&!mission.failed&&!mission.landed&&mission.returning;++i)mission.step(.02);assert(mission.landed&&!mission.failed);
 TerminalService service;assert(service.request(mission,true));for(int i=0;i<1000&&service.busy();++i)service.update(mission,true,.25);assert(service.phase==TerminalService::Phase::Ready);
 TerminalTow tow;assert(tow.request(mission,service,true,true));for(int i=0;i<6000&&tow.active();++i)tow.update(mission,.1,[](TowPose){return true;});assert(tow.staged());
 std::cout<<"Terminal tow: both winged vehicles, safety stops, continuous movement and fuel conservation passed\n";
}
