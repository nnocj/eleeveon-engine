#include "eleeveon/engine/InlandTransport.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){
 auto road=inlandRoadSurface();assert(road.serviceOnly&&road.width==240.f);
 assert(inlandDeck(0.)==aerospaceRunwayElevation);
 for(size_t i=1;i<road.sections.size();++i){double length=(road.sections[i].distance-road.sections[i-1].distance)*region::metresPerAtlasUnit;assert(length>0&&std::abs(road.heights[i]-road.heights[i-1])/length<=.081);}
 // Actual atlas terrain, physical deck, swept footprint and continuous grade.
 for(double d=0.;d<=inlandLength;d+=.25){auto p=inlandPose(d);assert(inlandFootprint(d));assert(inlandDeck(d)+.02>=recoveryGround(p.x,p.z));if(d>inlandBridgeStart+1){auto q=inlandAtlas(p);auto h=road.sample(q);assert(std::isfinite(h)&&std::abs(h-inlandDeck(d))<.08);}
  for(double side:{-5.5,0.,5.5})for(double end:{-7.,0.,9.}){double x=p.x+side*std::cos(p.heading)+end*std::sin(p.heading),z=p.z-side*std::sin(p.heading)+end*std::cos(p.heading);double h=road.sample(inlandAtlas({x,z,0.}));if(!std::isfinite(h))h=inlandDeck(d);assert(h+.02>=recoveryGround(x,z));}}

 for(int vehicle:{1,7}){
  Flight f;assert(f.selectVehicle(vehicle));f.stage=1;f.separated=f.launched=f.returning=f.landed=true;f.fuel=f.stageSpec(1).propellant;f.shield=1.;f.time=1234.;f.p=planet::rotateToInertial(f.planet,planet::position(f.planet,planet::atlasToGeo(f.planet,aerospaceStagingX,aerospaceStagingZ,aerospaceRunwayElevation)),-f.time);f.v=planet::rotatingAirVelocity(f.planet,f.p);f.groundHeading=0.;f.booster.fuel=1200;
  TerminalTow tow;InlandTransport transfer;auto clear=[](InlandPose){return true;};assert(!transfer.request(f,tow,true,clear));tow.phase=TerminalTow::Phase::Staged;tow.vehicle=vehicle;assert(!transfer.request(f,tow,false,clear));assert(!transfer.request(f,tow,true,[](InlandPose p){return p.x>5400;}));assert(transfer.request(f,tow,true,clear));assert(!transfer.request(f,tow,true,clear));
  auto old=f.p;transfer.update(f,.1,[](InlandPose){return false;});assert(transfer.phase==InlandTransport::Phase::Blocked&&planet::norm(f.p-old)==0.);
  const double upper=f.fuel,booster=f.booster.fuel;int i=0;for(;i<5000&&transfer.active();++i){auto p=surfaceFlightPosition(f.planet,f.p,f.time);transfer.update(f,.1,clear);auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(planet::norm(q-p)<=.202);assert(f.fuel==upper&&f.booster.fuel==booster&&f.vehicle==vehicle&&f.landed&&f.returning);assert(std::abs(q.y-inlandDeck(transfer.distance))<.001);}
  assert(transfer.received()&&f.airSpeed()<1e-6);auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::hypot(q.x-inlandReceivingX,q.z-inlandReceivingZ)<.01);assert(!transfer.request(f,tow,true,clear));
 }
 Flight mission;assert(mission.selectVehicle(1));mission.p=planet::position(mission.planet,planet::atlasToGeo(mission.planet,3100,1600,5));mission.v=planet::rotatingAirVelocity(mission.planet,mission.p);mission.launched=mission.automatic=true;
 for(int i=0;i<100000&&!mission.orbit&&!mission.failed&&mission.automatic;++i)mission.step(.02);assert(mission.orbit&&!mission.failed&&mission.startReturn());
 for(int i=0;i<1600000&&!mission.failed&&!mission.landed&&mission.returning;++i)mission.step(.02);assert(mission.landed&&!mission.failed);
 TerminalService service;assert(service.request(mission,true));for(int i=0;i<1000&&service.busy();++i)service.update(mission,true,.25);assert(service.phase==TerminalService::Phase::Ready);
 TerminalTow tow;assert(tow.request(mission,service,true,true));for(int i=0;i<6000&&tow.active();++i)tow.update(mission,.1,[](TowPose){return true;});assert(tow.staged());
 InlandTransport transfer;assert(transfer.request(mission,tow,true,[](InlandPose){return true;}));for(int i=0;i<5000&&transfer.active();++i)transfer.update(mission,.1,[](InlandPose){return true;});assert(transfer.received());
 std::cout<<"Shared bridge deck, safe ground transfer, both winged vehicles, full launch-to-receiving sequence passed\n";
}
