#pragma once
#include "TerminalTow.hpp"
#include "InlandTransportRoute.hpp"
namespace eleeveon::engine::space {
struct InlandTransport {
 enum class Phase {Idle,Moving,Blocked,Received,Interrupted};
 Phase phase=Phase::Idle;double distance=0.,speed=0.;int vehicle=-1;
 bool active()const{return phase==Phase::Moving||phase==Phase::Blocked;}
 bool received()const{return phase==Phase::Received;}
 template<class StaticClear> bool request(const Flight& f,const TerminalTow& tow,bool unoccupied,StaticClear clear){
  if(phase!=Phase::Idle||!tow.staged()||tow.vehicle!=f.vehicle||!unoccupied||!f.landed||!f.returning||f.failed||f.orbit||!f.runwayRecovery()||f.stage!=1||!f.separated||!std::isfinite(f.airSpeed())||f.airSpeed()>.1||!std::isfinite(f.fuel)||std::abs(f.fuel-f.stageSpec(1).propellant)>1e-6)return false;
  auto q=surfaceFlightPosition(f.planet,f.p,f.time);if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||!std::isfinite(f.groundHeading)||std::hypot(q.x-aerospaceStagingX,q.z-aerospaceStagingZ)>.1||std::abs(q.y-inlandDeck(0))>.1||std::abs(std::remainder(f.groundHeading,2*planet::pi))>.1)return false;
  for(double d=0.;d<inlandLength;d+=2.)if(!inlandFootprint(d)||!clear(inlandPose(d)))return false;
  if(!inlandFootprint(inlandLength)||!clear(inlandPose(inlandLength))||!clear(inlandPose(inlandDeckEnd)))return false;
  distance=speed=0.;vehicle=f.vehicle;phase=Phase::Moving;return true;
 }
 template<class Clear> void update(Flight& f,double dt,Clear clear){
  if(!active()||!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.1);
  auto p=inlandPose(distance);auto q=surfaceFlightPosition(f.planet,f.p,f.time);
  if(!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||f.vehicle!=vehicle||!f.landed||f.failed||!f.returning||f.orbit||std::hypot(q.x-p.x,q.z-p.z)>.15||std::abs(q.y-inlandDeck(distance))>.15){phase=Phase::Interrupted;speed=0.;return;}
  double nextSpeed=std::min({2.,speed+.45*dt,std::sqrt(2.*.6*(inlandLength-distance))});
  double next=std::min(inlandLength,distance+nextSpeed*dt);
  if(!clear(inlandPose(next))||!clear(inlandPose(next+12.))){phase=Phase::Blocked;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);return;}
  if(!inlandFootprint(next)){phase=Phase::Interrupted;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);return;}
  auto target=inlandPose(next);auto old=f.p;f.time+=dt;
  f.p=planet::rotateToInertial(f.planet,planet::position(f.planet,planet::atlasToGeo(f.planet,target.x,target.z,inlandDeck(next))),-f.time);
  f.v=(f.p-old)*(1./dt);f.groundHeading=target.heading;distance=next;speed=nextSpeed;phase=Phase::Moving;
  if(inlandLength-distance<1e-6){distance=inlandLength;phase=Phase::Received;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);f.returnStatus="East Coastal receiving bay - launch transport still required";}
 }
 const char* status()const{switch(phase){case Phase::Idle:return "Awaiting heavy transfer request";case Phase::Moving:return "Heavy transfer to East Coastal bay";case Phase::Blocked:return "Transfer stopped - clear corridor";case Phase::Received:return "Received - launch assembly not yet available";case Phase::Interrupted:return "Transfer interrupted - safety interlock";}return "Unknown";}
};
}
