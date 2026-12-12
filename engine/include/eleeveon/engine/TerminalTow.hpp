#pragma once
#include "TerminalService.hpp"
#include "RecoveryInteraction.hpp"
namespace eleeveon::engine::space {
// Ground-only tow on the existing west service corridor. The inland launch
// stack remains a separate facility; arrival here never creates launch fuel.
struct TowPose {double x,z,heading;};
inline constexpr double towStraight=8.,towRadius=7.,towArc=towRadius*planet::pi/2.;
inline constexpr double towLength=towStraight+towArc+(aerospaceStagingZ-(aerospaceStandZ+towRadius));
inline TowPose terminalTowPose(double distance){
 double d=std::clamp(distance,0.,towLength+14.);
 if(d<towStraight)return {aerospaceStandX-d,aerospaceStandZ,-planet::pi/2};
 if(d<towStraight+towArc){double a=(d-towStraight)/towRadius;return {aerospaceStandX-towStraight-towRadius*std::sin(a),aerospaceStandZ+towRadius*(1-std::cos(a)),-planet::pi/2+a};}
 return {aerospaceStagingX,aerospaceStandZ+towRadius+d-towStraight-towArc,0.};
}
inline bool towFootprint(TowPose p){
 for(double side:{-5.5,0.,5.5})for(double end:{-7.,0.,9.}){
  const double x=p.x+side*std::cos(p.heading)+end*std::sin(p.heading),z=p.z-side*std::sin(p.heading)+end*std::cos(p.heading);
  if(!region::inTarget({x,z})||!terminalBuildingClear(x,z,1.)||!landFootprint({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))},4,4,worldCoasts()))return false;
 }
 return true;
}
struct TerminalTow {
 enum class Phase{Idle,Towing,Blocked,Staged,Interrupted};
 Phase phase=Phase::Idle;double distance=0.,speed=0.;int vehicle=-1;
 bool active()const{return phase==Phase::Towing||phase==Phase::Blocked;}
 bool staged()const{return phase==Phase::Staged;}
 bool request(const Flight& f,const TerminalService& service,bool crewClear,bool unoccupied){
  if(phase!=Phase::Idle||!unoccupied||service.phase!=TerminalService::Phase::Ready||!TerminalService::eligible(f,crewClear)||std::abs(f.fuel-f.stageSpec(1).propellant)>1e-6)return false;
  auto q=surfaceFlightPosition(f.planet,f.p,f.time);if(std::hypot(q.x-aerospaceStandX,q.z-aerospaceStandZ)>.1||std::abs(std::remainder(f.groundHeading+planet::pi/2,2*planet::pi))>.1)return false;
  for(double d=0;d<=towLength;d+=.5)if(!towFootprint(terminalTowPose(d)))return false;
  if(!towFootprint(terminalTowPose(towLength)))return false;
  distance=speed=0.;vehicle=f.vehicle;phase=Phase::Towing;return true;
 }
 template<class Clear> void update(Flight& f,double dt,Clear clear){
  if(!active()||!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.1);
  auto p=terminalTowPose(distance);auto q=surfaceFlightPosition(f.planet,f.p,f.time);
  if(f.vehicle!=vehicle||!f.landed||f.failed||!f.returning||f.orbit||std::hypot(q.x-p.x,q.z-p.z)>.15){phase=Phase::Interrupted;speed=0.;return;}
  const double left=towLength-distance;
  const double nextSpeed=std::min({2.,speed+.6*dt,std::sqrt(2.*.8*left)});
  const double next=std::min(towLength,distance+nextSpeed*dt);
  // Reserve the swept corridor and the tug ahead. Stop immediately on an occupied route.
  if(!clear(terminalTowPose(std::min(towLength+12.,next+12.)))||!clear(terminalTowPose(next))){phase=Phase::Blocked;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);return;}
  auto target=terminalTowPose(next);if(!towFootprint(target)){phase=Phase::Interrupted;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);return;}
  auto old=f.p;f.time+=dt;f.p=planet::rotateToInertial(f.planet,planet::position(f.planet,planet::atlasToGeo(f.planet,target.x,target.z,aerospaceRunwayElevation)),-f.time);
  f.v=(f.p-old)*(1./dt);f.groundHeading=target.heading;distance=next;speed=nextSpeed;phase=Phase::Towing;
  if(towLength-distance<1e-6){phase=Phase::Staged;speed=0.;f.v=planet::rotatingAirVelocity(f.planet,f.p);f.returnStatus="Staged - awaiting launch transport and assembly";}
 }
 const char* status()const{switch(phase){case Phase::Idle:return "Awaiting tow request";case Phase::Towing:return "Towing to assembly staging bay";case Phase::Blocked:return "Tow stopped - clear service route";case Phase::Staged:return "Staged - inland transport required";case Phase::Interrupted:return "Tow interrupted - safety interlock";}return "Unknown";}
};
}
