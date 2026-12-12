#pragma once
#include "Aerospace.hpp"
namespace eleeveon::engine::space {
// The physical reference point is the pad contact or the tower attachment,
// not the centre of the rendered cylinder. All coordinates use atlas metres.
inline constexpr double boosterDeckHeight=5.;
inline constexpr double boosterBodyHeight=14.;
inline constexpr double boosterTowerCaptureOffset=25.;
struct BoosterWorldPose {
 bool valid=false,local=false,tower=false,secured=false,failed=false;
 planet::Vec contact{}; double centerY=0,arms=0,flow=0,fuel=0,speed=0,clock=0;
};
inline BoosterWorldPose boosterWorldPose(const Flight& f){
 BoosterWorldPose out; if(!f.separated||f.booster.state==StageRecovery::Attached)return out;
 const auto& b=f.booster;out.clock=f.separationTime+b.elapsed;
 out.contact=surfaceFlightPosition(f.planet,b.p,out.clock);
 auto q=out.contact;out.valid=norm(b.p)>0&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z);
 out.local=out.valid&&surfaceFlightVisible(q,true,false);
 out.tower=b.tower;out.secured=b.state==StageRecovery::Captured||b.state==StageRecovery::Landed;out.failed=b.state==StageRecovery::Failed;
 // Keep one reference convention for the whole approach: the tower catches
 // the upper attachment, whereas the landing pad touches the engine end.
 out.centerY=q.y+(b.tower?-boosterBodyHeight/2:boosterBodyHeight/2);
 out.arms=b.arms;out.flow=b.consumption;out.fuel=b.fuel;out.speed=norm(b.v-rotatingAirVelocity(f.planet,b.p));return out;
}
inline const char* boosterStateLabel(StageRecovery::State s){switch(s){case StageRecovery::Coast:return "COAST";case StageRecovery::Boostback:return "BOOSTBACK";case StageRecovery::EntryBurn:return "ENTRY BURN";case StageRecovery::Braking:return "LANDING BURN";case StageRecovery::Landed:return "LANDED ON ZEVOTU";case StageRecovery::Captured:return "CAPTURED ON ZEVOTU";case StageRecovery::Failed:return "RECOVERY FAILED";default:return "ATTACHED";}}
// Transfer time can advance very rapidly. Retain the finite integration step
// and carry any unfinished recovery time into subsequent rendered frames.
inline void advanceIndependentBooster(Flight& f,double& backlog,double elapsed){
 if(!f.separated||!f.booster.active()){backlog=0;return;}
 if(std::isfinite(elapsed)&&elapsed>0)backlog+=elapsed;
 double remaining=std::min(backlog,20.);while(remaining>1e-8&&f.booster.active()){
  double h=std::min(.02,remaining);f.booster.step(f.planet,h);remaining-=h;backlog-=h;
 }
 f.discardedStage={f.booster.p,f.booster.v,f.booster.active()||f.booster.state==StageRecovery::Captured||f.booster.state==StageRecovery::Landed};
 if(!f.booster.active())backlog=0;
}
struct BoosterClockGuard {
 Flight& f;double& days;double& backlog; double initialDays,initialElapsed,initialSeparation;bool separated;
 BoosterClockGuard(Flight& flight,double& d,double& pending):f(flight),days(d),backlog(pending),initialDays(d),initialElapsed(flight.booster.elapsed),initialSeparation(flight.separationTime),separated(flight.separated){}
 ~BoosterClockGuard(){if(!separated||!f.separated||initialSeparation!=f.separationTime||f.booster.elapsed<initialElapsed){backlog=0;return;}advanceIndependentBooster(f,backlog,std::max(0.,(days-initialDays)*86400.-(f.booster.elapsed-initialElapsed)));}
};
// Tower supports and the fixed two-metre-high concrete deck are real obstacles.
// Rectangular tests share the rendered footprint (metres, not atlas units).
inline bool boosterFacilitySolid(double x,double y,double z,double margin=0.){
 const auto s=boosterLandingSite;double dx=x-s.x,dz=z-s.z;
 if(y<boosterDeckHeight&&y>=3.-margin&&std::abs(dx)<15+margin&&std::abs(dz)<15+margin)return true;
 if(y>=boosterDeckHeight-margin&&y<=boosterDeckHeight+36+margin&&std::abs(dx-8)<1.5+margin&&std::abs(dz)<2+margin)return true;
 return false;
}
inline bool boosterGroundObstacle(double x,double z,double margin=0.){return boosterFacilitySolid(x,4.,z,margin)||boosterFacilitySolid(x,6.,z,margin);}
}
