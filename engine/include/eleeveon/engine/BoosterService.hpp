#pragma once
#include "BoosterWorld.hpp"
#include "TerminalService.hpp"
namespace eleeveon::engine::space {
// Independent ground turnaround. Fuel is conserved in a dedicated, finite
// first-stage depot; it cannot be used to create an attached launch stack.
struct BoosterService {
 enum Phase {Idle,Inspection,Lowering,Refuelling,Ready,SupplyRequired,Interrupted};
 Phase phase=Idle; double stock=800000.,elapsed=0.,initialFuel=0.,transferred=0.,captureHeight=0.,mission=-1.; int vehicle=-1; unsigned completed=0;
 static constexpr double inspectionSeconds=10.,loweringRate=.5,pumpRate=2400.;
 bool busy()const{return phase==Inspection||phase==Lowering||phase==Refuelling;}
 void clearMission(){phase=Idle;elapsed=initialFuel=transferred=captureHeight=0.;mission=-1.;vehicle=-1;}
 static bool secured(const Flight& f){
  if(!validVehicle(f.vehicle)||!f.launched||!f.separated||!f.returning||!f.landed||f.failed||f.orbit)return false;
  const auto& b=f.booster;auto q=boosterWorldPose(f);
  return q.local&&q.secured&&std::isfinite(q.speed)&&q.speed<.1&&std::isfinite(b.fuel)&&b.fuel>=0&&b.fuel<=f.stageSpec(0).propellant&&std::abs(b.capacity-f.stageSpec(0).propellant)<1e-6&&std::hypot(q.contact.x-boosterLandingSite.x,q.contact.z-boosterLandingSite.z)<=(b.tower?2.:8.)&& (b.tower?b.state==StageRecovery::Captured&&b.arms>=.95&&q.contact.y>=boosterDeckHeight+boosterBodyHeight-.05&&q.contact.y<=boosterDeckHeight+boosterTowerCaptureOffset+.05:b.state==StageRecovery::Landed&&std::abs(q.contact.y-boosterDeckHeight)<.05);
 }
 bool request(const Flight& f,bool clear){if(phase!=Idle||!clear||!secured(f))return false;vehicle=f.vehicle;mission=f.separationTime;initialFuel=f.booster.fuel;transferred=elapsed=0.;captureHeight=boosterWorldPose(f).contact.y;phase=Inspection;return true;}
 void update(Flight& f,double dt,bool clear){
  if(!busy()||!std::isfinite(dt)||dt<=0)return;
  if(f.vehicle!=vehicle||f.separationTime!=mission||!secured(f)){phase=Interrupted;return;}
  if(!clear)return;dt=std::min(dt,.25);auto& b=f.booster;
  if(phase==Inspection){elapsed+=dt;if(elapsed>=inspectionSeconds){elapsed=0.;phase=b.tower?Lowering:Refuelling;}return;}
  if(phase==Lowering){auto q=boosterWorldPose(f).contact;const double bottom=boosterDeckHeight+boosterBodyHeight;double next=std::max(bottom,q.y-loweringRate*dt);bool landed=next<=bottom+1e-7;
   // Same physical cylinder position at the moment the contact convention
   // changes from top attachment to bottom contact. No visual teleport.
   if(landed){next=boosterDeckHeight;b.tower=false;b.state=StageRecovery::Landed;b.arms=0.;phase=Refuelling;}
   b.elapsed+=dt;b.p=rotateToInertial(f.planet,position(f.planet,atlasToGeo(f.planet,q.x,q.z,next)),-(f.separationTime+b.elapsed));b.v=rotatingAirVelocity(f.planet,b.p);b.consumption=0.;f.discardedStage={b.p,b.v,true};return;
  }
  double amount=std::min({pumpRate*dt,std::max(0.,stock),std::max(0.,b.capacity-b.fuel)});b.fuel+=amount;stock-=amount;transferred+=amount;
  if(b.capacity-b.fuel<1e-6){phase=Ready;++completed;}else if(stock<=1e-6)phase=SupplyRequired;
 }
 double progress(const Flight& f)const{switch(phase){case Inspection:return .1*std::clamp(elapsed/inspectionSeconds,0.,1.);case Lowering:return .1+.2*std::clamp((captureHeight-boosterWorldPose(f).contact.y)/std::max(.01,captureHeight-boosterDeckHeight-boosterBodyHeight),0.,1.);case Refuelling:case SupplyRequired:return .3+.7*std::clamp(transferred/std::max(1.,f.booster.capacity-initialFuel),0.,1.);case Ready:return 1.;default:return 0.;}}
 const char* status()const{switch(phase){case Idle:return "Awaiting booster inspection";case Inspection:return "Inspecting recovered first stage";case Lowering:return "Tower carriage lowering first stage";case Refuelling:return "First-stage depot refuelling";case Ready:return "Booster serviced - assembly required";case SupplyRequired:return "Stopped - first-stage depot exhausted";default:return "Interrupted - recovery interlock";}}
 bool ready(const Flight& f)const{return phase==Ready&&vehicle==f.vehicle&&mission==f.separationTime&&secured(f)&&!f.booster.tower&&std::abs(f.booster.fuel-f.stageSpec(0).propellant)<1e-6;}
};
inline bool componentsServiced(const Flight& f,const TerminalService& upper,const BoosterService& booster){return booster.ready(f)&&upper.phase==TerminalService::Phase::Ready&&upper.vehicle==f.vehicle&&std::abs(f.fuel-f.stageSpec(1).propellant)<1e-6&&f.shield==1.;}
}
