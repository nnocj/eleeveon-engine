#pragma once
#include "IntercontinentalDeparture.hpp"
#include "IntercontinentalRamp.hpp"
namespace eleeveon::engine::planet::aviation_global {
// The authored airport uses the existing offshore deck, never the sea below it.
inline Flight gateAircraft(int airport,Class type=Class::Passenger){Flight f;f.route.type=type;f.route.to=airport;f.location=airport==0?RunwayArrival::local(0,aerospaceStandX,aerospaceStandZ):RunwayArrival::local(airport,-620,0);f.heading=airport==0?pi/2:3*pi/2;f.speed=0;return f;}
inline bool authoredRampExit(const Flight& f,Geo& out){if(f.speed>.01||global::distance(f.location,gateAircraft(0).location)>.15)return false;auto d=aviation::design(previewModel(f.route.type));for(int side:{1,-1}){auto q=advance(advance(f.location,f.heading,d.length*.33),f.heading+side*pi/2,d.radius+3.5);q.alt=f.location.alt;if(RunwayArrival::pavement(0,q)&&!parkedObstacle(f,q)){out=q;return true;}}return false;}
inline bool gateNearby(Geo player,const Flight& f,double limit=6){Geo exit;return authoredRampExit(f,exit)&&global::distance(player,exit)<=limit&&std::abs(player.alt-exit.alt)<2.;}
inline bool canAssignGate(Geo player,Class oldType,Class nextType){
 auto old=gateAircraft(0,oldType),next=gateAircraft(0,nextType);Geo exit;
 return gateNearby(player,old,25)&&authoredRampExit(next,exit)&&!parkedObstacle(next,player);
}
struct ConnectedDispatch {
 std::array<double,airportCount> depot=[] {std::array<double,airportCount> a{};a.fill(1000000.);return a;}();
 bool begin(Flight& f,RunwayDeparture& departure,Plan p,bool reuse){
  if(p.from<0||p.from>=airportCount||!p.valid||!std::isfinite(depot[p.from])||depot[p.from]<0)return false;
  Flight next;RunwayDeparture d;if(!d.begin(next,p))return false;
  if(reuse&&(!std::isfinite(f.speed)||f.speed<0||f.speed>.01||!std::isfinite(f.location.alt)||std::abs(f.location.alt-next.location.alt)>.2||f.route.to!=p.from||f.route.type!=p.type||global::distance(f.location,next.location)>.15||!std::isfinite(f.fuel)||f.fuel<0))return false;
  double existing=reuse?f.fuel:0.,needed=std::max(0.,next.fuel-existing);if(needed>depot[p.from])return false;
  next.fuel=existing+needed; if(next.fuel>profile(p.type).capacity)return false;
  // Recompute rotation for actual carried fuel, including any surplus.
  d.rotation=rotationSpeed(p.type,next.fuel,d.ground,RunwayDeparture::envelope(p.type).rotation);
  auto check=next;auto trial=d;for(int i=0;i<160&&trial.active();++i)trial.step(check,30);if(trial.phase!=RunwayDeparture::Phase::Complete)return false;
  depot[p.from]-=needed;f=next;departure=d;return true;
 }
};
// Servicing is explicit and time-based. Departure remains the existing atomic
// dispatch operation; a partial or cancelled service never creates fuel.
struct RampService {
 enum class Phase {Idle,Inspection,Refuelling,Ready,SupplyLimited,Cancelled};
 Phase phase=Phase::Idle;int airport=-1;Class type=Class::Passenger;double target=0,inspection=0,delivered=0;
 bool active()const{return phase==Phase::Inspection||phase==Phase::Refuelling;}
 const char* label()const{switch(phase){case Phase::Inspection:return "Ramp inspection";case Phase::Refuelling:return "Refuelling - dispatch locked";case Phase::Ready:return "Service complete";case Phase::SupplyLimited:return "Depot supply insufficient";case Phase::Cancelled:return "Service cancelled";default:return "No service requested";}}
 static double flow(Class c){return c==Class::PrivateProp?.8:c==Class::PrivateJet?15.:60.;}
 static bool parked(const Flight& f,const RunwayArrival& a){return a.phase==RunwayArrival::Phase::Parked&&f.state==State::ArrivalHold&&f.route.to>=0&&f.route.to<airportCount&&a.airport==f.route.to&&f.speed>=0&&f.speed<.01&&std::abs(f.location.alt-gateAircraft(f.route.to,f.route.type).location.alt)<.2&&global::distance(f.location,gateAircraft(f.route.to,f.route.type).location)<.15&&std::isfinite(f.fuel)&&f.fuel>=0&&f.fuel<=profile(f.route.type).capacity;}
 bool start(const Flight& f,const RunwayArrival& a,Plan p){if(active()||!parked(f,a)||!p.valid||p.from!=f.route.to||p.type!=f.route.type)return false;double need=RunwayDeparture::dispatchFuel(p);if(!std::isfinite(need)||need<0||need>profile(p.type).capacity)return false;airport=p.from;type=p.type;target=std::max(f.fuel,need);inspection=20;delivered=0;phase=Phase::Inspection;return true;}
 void cancel(){if(active())phase=Phase::Cancelled;}
 void step(Flight& f,const RunwayArrival& a,ConnectedDispatch& supply,double seconds){if(!active()||!std::isfinite(seconds)||seconds<=0)return;if(!parked(f,a)||f.route.to!=airport||f.route.type!=type){cancel();return;}seconds=std::min(seconds,240.);if(phase==Phase::Inspection){double used=std::min(inspection,seconds);inspection-=used;seconds-=used;if(inspection>0)return;phase=Phase::Refuelling;}
  if(f.fuel>=target-1e-8){phase=Phase::Ready;return;}auto& depot=supply.depot[airport];if(!std::isfinite(depot)||depot<=0){phase=Phase::SupplyLimited;return;}double amount=std::min({target-f.fuel,depot,flow(type)*seconds});f.fuel+=amount;depot-=amount;delivered+=amount;if(f.fuel>=target-1e-8)phase=Phase::Ready;else if(depot<=1e-8)phase=Phase::SupplyLimited;
 }
};
}
