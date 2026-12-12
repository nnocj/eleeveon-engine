#pragma once
#include "TransferPlanning.hpp"
#include "MissionTrajectory.hpp"
#include "DestinationOrbit.hpp"
#include "RoundTripBudget.hpp"
namespace eleeveon::engine::space {
// Impulsive patched-conic approximation; finite-thrust escape/capture not modeled.
enum class TransferPhase { Idle, Waiting, DepartureBurn, Coast, ArrivalBurn, Captured, Failed };
struct TransferExecution {
 RoundTripBudget roundTrip{}; TransferPhase phase=TransferPhase::Idle;
 DestinationOrbit parking{}; TransferPlan plan{}; MissionTrajectory trajectory{}; double waiting=0, clock=0; bool homeward=false; int origin=2; bool departed=false, captured=false, rejected=false;
 static bool burn(Flight& f,double dv,double exhaust=0){if(exhaust<=0)exhaust=f.stageSpec(f.stage).exhaust;double cost=(f.dry+f.fuel)*(-std::expm1(-dv/exhaust));if(!std::isfinite(cost)||cost>f.fuel+1e-8)return false;f.fuel=std::max(0.,f.fuel-cost);return true;}
 bool begin(Transfer& t,int target,Flight& f,double epoch){if(t.active||t.arrived){f.returnStatus="Finish current transfer before selecting another destination";return false;}if(!f.recoveryCapable()&&target==7){f.returnStatus="Lunar mission requires recovery equipment or assisted provisioning";return false;}*this={};Transfer candidate;if(!candidate.begin(target,f)){f.returnStatus="Transfer requires a valid undocked orbit and destination";return false;}plan=localBurnBudget(planTransfer(candidate,f,epoch),f,2,target,celestial[2].radius+std::max(200000.,f.altitude()),celestial[target].radius+200000.);if(!plan.valid||!plan.affordable){rejected=true;phase=TransferPhase::Failed;f.returnStatus="Outbound transfer exceeds available delta-v";return false;}roundTrip=roundTripBudget(candidate,f,plan,epoch);f.returnStatus=roundTrip.affordable?"Orbital round-trip budget available (surface excluded)":"Warning: orbital round-trip fuel insufficient or unknown";phase=TransferPhase::Waiting;waiting=plan.wait;t=candidate;trajectory.destination=target;trajectory.centre=target==7?2:-1;trajectory.epoch=epoch+waiting;trajectory.longitude=target==7?std::atan2(f.p.z,f.p.x):orbitalLongitude(2,trajectory.epoch);trajectory.sample(t,0);f.throttle=0;f.automatic=false;return true;}
 static double recoveryReserve(const Flight& f,double radius){
  const double rp=f.planet.radius-15000.,mu=f.planet.mu();
  if(radius<=f.planet.radius||rp<=0)return INFINITY;
  return 1.15*std::max(0.,std::sqrt(mu/radius)-std::sqrt(mu*(2/radius-2/(radius+rp))));
 }
 bool beginReturn(Transfer& t,Flight& f,double epoch){
  if(!t.arrived||!captured||!parking.valid||t.destination==2){f.returnStatus="Return requires completed arrival burn";return false;}
  if(!f.recoveryCapable()){f.returnStatus="Vehicle lacks Zevotu recovery capability";return false;}
  Transfer candidate=t; std::swap(candidate.startRadius,candidate.endRadius); candidate.origin=t.destination;candidate.destination=2; candidate.elapsed=0; candidate.active=true; candidate.arrived=false;
  auto next=localBurnBudget(planTransfer(candidate,f,epoch),f,t.destination,2,norm(parking.p),celestial[2].radius+200000.); if(t.destination==7)next.wait=0;
  if(!next.valid||!next.affordable||next.departure+next.arrival+recoveryReserve(f,celestial[2].radius+200000.)*next.exhaust/f.stageSpec(f.stage).exhaust>next.availableDeltaV){rejected=true;f.returnStatus="Insufficient fuel for return and safe deorbit reserve";return false;}
  int source=t.destination; double angle=trajectory.longitude+pi; if(source==7)angle+=std::sqrt(t.mu/std::pow(celestial[7].orbit,3))*std::max(0.,parking.epoch-trajectory.epoch-t.duration); *this={}; homeward=true;phase=TransferPhase::Waiting;origin=source;plan=next;waiting=next.wait;t=candidate;trajectory.origin=source;trajectory.destination=2;trajectory.centre=source==7?2:-1;trajectory.epoch=epoch+waiting;trajectory.longitude=source==7?angle:orbitalLongitude(source,trajectory.epoch);trajectory.sample(t,0);f.returnStatus="Return transfer scheduled";return true;
 }
 bool finishReturn(Transfer& t,Flight& f){
  if(!homeward||!t.arrived||!captured)return false;
  // The paid patched-conic arrival burn establishes a local circular orbit.
  // Convert heliocentric state into a planet-centred parking state before recovery.
  Vec homePosition=trajectory.position,homeVelocity=trajectory.velocity;
  if(trajectory.centre!=2){DestinationOrbit home;if(!home.establish(2,trajectory.velocity*-1,trajectory.epoch+trajectory.elapsed))return false;homePosition=home.p;homeVelocity=home.v;}
  double r=norm(homePosition);if(r<f.planet.radius+100000.||!std::isfinite(r)){f.returnStatus="Invalid home capture radius";return false;}
  Vec tangent=homeVelocity-homePosition*(dot(homePosition,homeVelocity)/(r*r));double speed=norm(tangent);if(!(speed>0)){f.returnStatus="Invalid home capture velocity";return false;}
  if(f.fuel<0||f.failed||f.landed||!f.launched||!f.recoveryCapable()){f.returnStatus="Home capture complete; recovery unavailable";return false;}
  f.p=homePosition;f.v=tangent*(std::sqrt(f.planet.mu()/r)/speed);f.orbit=true;f.throttle=0;f.returning=false;f.docked=false;
  if(!f.startReturn()){f.returnStatus="Home orbit captured - B retry recovery or Y refuel";}
  t={};homeward=false;parking={};return true;
 }
 double step(Transfer& t,Flight& f,double dt){if(!t.active||!std::isfinite(dt)||dt<=0)return 0;double used=std::min(waiting,dt);waiting-=used;dt-=used;if(waiting<=0&&!departed){phase=TransferPhase::DepartureBurn;if(!burn(f,plan.departure,plan.exhaust)){t.active=false;rejected=true;phase=TransferPhase::Failed;f.returnStatus="Departure burn failed: insufficient fuel";return used;}departed=true;phase=TransferPhase::Coast;}if(departed){double coast=std::min(dt,t.duration-t.elapsed);t.step(coast);trajectory.sample(t,t.elapsed);used+=coast;if(t.arrived){phase=TransferPhase::ArrivalBurn;captured=burn(f,plan.arrival,plan.exhaust);if(captured&&!homeward){captured=parking.establish(t.destination,trajectory.position*-1,trajectory.epoch+t.duration);}phase=captured?TransferPhase::Captured:TransferPhase::Failed;if(!captured){rejected=true;f.returnStatus="Arrival burn failed: insufficient fuel";}}}clock+=used;return used;}
 double speed(const Transfer& t)const{if(!departed||t.duration<=0)return 0;double r=t.radius();return captured?std::sqrt(t.mu/t.endRadius):std::sqrt(std::max(0.,t.mu*(2/r-2/(t.startRadius+t.endRadius))));}
};
// Real-time presentation clock. The transfer retains its original SI duration,
// analytic trajectory and departure/arrival fuel costs. Speed modes do not
// alter physical velocity. An eased progress curve slows both endpoints.
inline double transferCoastSeconds(int warp){return warp>=20?24.:warp>=5?45.:90.;}
inline double transferWaitSeconds(int warp){return warp>=20?3.:warp>=5?6.:12.;}
inline const char* transferPaceName(int warp){return warp>=20?"Express":warp>=5?"Fast":"Scenic";}
inline double transferEasedProgress(double u){
 u=std::clamp(u,0.,1.);bool reverse=u>.5;if(reverse)u=1.-u;
 // Integral of a symmetric beta(6,6) rate: five vanishing derivatives
 // at the endpoints leave meaningful screen time for planetary close-ups.
 double p=u*u*u*u*u*u*(462.+u*(-1980.+u*(3465.+u*(-3080.+u*(1386.-252.*u)))));
 return reverse?1.-p:p;
}
inline double transferPresentationProgress(double p){
 p=std::clamp(p,0.,1.);if(p==0.||p==1.)return p;
 double lo=0.,hi=1.;for(int i=0;i<40;++i){double mid=(lo+hi)*.5;if(transferEasedProgress(mid)<p)lo=mid;else hi=mid;}return (lo+hi)*.5;
}
inline double transferWaitRemaining(const TransferExecution& e,int warp){
 return !e.departed&&e.plan.wait>0.?transferWaitSeconds(warp)*std::clamp(e.waiting/e.plan.wait,0.,1.):0.;
}
inline double transferRealRemaining(const Transfer& t,const TransferExecution& e,int warp){
 if(!t.active||t.duration<=0.||e.rejected)return 0.;
 return transferWaitRemaining(e,warp)+transferCoastSeconds(warp)*(1.-transferPresentationProgress(t.progress()));
}
inline double transferClockRate(const Transfer& t,const TransferExecution& e,int warp){
 if(!t.active||t.duration<=0.)return 0.;
 if(!e.departed&&e.waiting>0.&&e.plan.wait>0.)return e.plan.wait/transferWaitSeconds(warp);
 double u=transferPresentationProgress(t.progress());
 double v=u*(1.-u);return t.duration/transferCoastSeconds(warp)*2772.*v*v*v*v*v;
}
// Analytic coast sampling, not large integration steps. Do not use for local
// powered flight, launch, docking or atmospheric entry. Cap only long hitches;
// normal low-FPS frames still advance the displayed real-time clock.
inline double advancePacedTransfer(Transfer& t,TransferExecution& e,Flight& f,double realDt,int warp){
 if(!t.active||!std::isfinite(realDt)||realDt<=0.||t.duration<=0.)return 0.;
 double remaining=std::min(realDt,.5),used=0.;
 if(!e.departed&&e.waiting>0.){
  double wait=transferWaitRemaining(e,warp);
  if(wait>remaining){return e.step(t,f,e.waiting*remaining/wait);}
  used+=e.step(t,f,e.waiting);remaining-=wait;
 }
 if(!t.active||remaining<=0.)return used;
 double u=transferPresentationProgress(t.progress());
 double next=std::min(1.,u+remaining/transferCoastSeconds(warp));
 double target=next>=1.-1e-10?t.duration:t.duration*transferEasedProgress(next);
 return used+e.step(t,f,std::max(0.,target-t.elapsed));
}
}
