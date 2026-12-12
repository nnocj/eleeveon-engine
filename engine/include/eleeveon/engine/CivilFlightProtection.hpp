#pragma once
#include "AircraftPhysics.hpp"
namespace eleeveon::engine {
// Gameplay protection for the shared civil aircraft, not a certified flight model.
struct CivilFlightProtection {
 enum Reason { Clear, LowEnergy, Terrain, Recovery, Bank };
 Reason reason=Clear; double noticeSeconds=0.; unsigned recoveries=0;
 static double safeSpeed(const AircraftPhysics& a, AircraftAir air){
  auto t=a.measure(air);double cl=a.spec.zeroLift+.45*a.flapPosition+a.spec.liftSlope*a.spec.stallAngle*.72;
  return 1.18*std::sqrt(2*a.spec.mass*space::zevotuGravity/(std::max(.05,t.density)*a.spec.wingArea*cl));
 }
 void tick(double dt){noticeSeconds=std::max(0.,noticeSeconds-dt);if(noticeSeconds==0.)reason=Clear;}
 const char* label()const{switch(reason){case LowEnergy:return "CAUTION: low airspeed / stall risk";case Terrain:return "CAUTION: terrain close / ahead";case Bank:return "CAUTION: level wings before ground contact";case Recovery:return "FLIGHT PROTECTION: emergency recovery completed";default:return "";}}
 // Valid runway final approaches are exempt from the terrain buffer, but not low-energy protection.
 bool guard(const AircraftPhysics& a,const AircraftInput& /*in*/,AircraftAir air,double ahead,bool runwayFinal,bool engine){
  if(a.grounded||a.damaged)return false;
  (void)engine;
  auto t=a.measure(air);double speed=safeSpeed(a,air), clearance=a.position.y-std::max(air.groundHeight,ahead);
  bool low=t.stalled||t.airspeed<speed*.88;
  bool bank=clearance<150.&&std::abs(a.roll())>.25;
  bool terrain=!runwayFinal&&clearance<std::max(100.,60.+std::max(0.,-t.verticalSpeed)*20.);
  if(!low&&!terrain&&!bank)return false;
  reason=low?LowEnergy:bank?Bank:Terrain;noticeSeconds=3.;
  return true;
 }
 // Last resort: explicit gameplay rescue after an airborne collision, never a silent
 // removal of collision detection. Return to the pre-step position, clear the
 // sampled obstacle, restore a level flyable attitude and safe air-relative speed.
 bool rescue(AircraftPhysics& a,const AircraftPhysics& before,AircraftAir air,double ahead,bool engine){
  if(!engine||before.grounded||before.damaged||!a.damaged)return false;
  a=before;double heading=before.yaw();a.position.y=std::max(before.position.y+80.,std::max(air.groundHeight,ahead)+150.);
  a.forward={std::sin(heading),0,std::cos(heading)};a.right={std::cos(heading),0,-std::sin(heading)};a.up={0,1,0};
  a.angularMomentum={};a.grounded=false;a.damaged=false;a.accumulator=0.;a.landingImpact=0.;
  double speed=std::max(45.,safeSpeed(a,air)*1.15);a.velocity=a.forward*speed+air.wind;a.velocity.y=0.;a.telemetry=a.measure(air);
  reason=Recovery;noticeSeconds=8.;++recoveries;return true;
 }
};
}
