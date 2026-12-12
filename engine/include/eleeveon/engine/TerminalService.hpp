#pragma once
#include "Aerospace.hpp"
#include "TowerAccess.hpp"
#include "TerminalSupport.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
// Game-time prototype turnaround at the existing terminal. No change to flight
// guidance, position, velocity, vehicle identity or booster propellant.
struct TerminalService {
 using Phase=TerminalServicePhase;
 static constexpr double inspectionSeconds=8.,maintenanceSeconds=12.,pumpRate=1200.;
 Phase phase=Phase::Idle;
 double elapsed=0.,initialFuel=0.,targetFuel=0.,transferred=0.,initialShield=1.;
 int vehicle=-1;
 unsigned completed=0;
 double stock=100000.; // kg, finite depot inventory per running game session
 void clearMission(){phase=Phase::Idle;elapsed=initialFuel=targetFuel=transferred=0.;initialShield=1.;vehicle=-1;}
 static bool supported(const Flight& f){return validVehicle(f.vehicle)&&f.activeRecoveryMode()!=RecoveryMode::CapsuleOcean;}
 static bool eligible(const Flight& f,bool crewClear){
  if(!crewClear||!supported(f)||!f.launched||!f.returning||!f.landed||f.failed||f.orbit||f.shuttleRollout||f.shuttleTaxi||f.stage!=1||!f.separated||f.airSpeed()>.1||!std::isfinite(f.airSpeed()))return false;
  const auto q=surfaceFlightPosition(f.planet,f.p,f.time);
  const bool atFacility=f.towerRecovery()?TowerAccess::secured(f)&&std::abs(q.y-recoveryGround(crewCaptureTower.x,crewCaptureTower.z)-crewCaptureHeight)<.01:f.runwayRecovery()?std::abs(q.y-aerospaceRunwayElevation)<.5&&std::hypot(q.x-aerospaceStandX,q.z-aerospaceStandZ)<2.:recoverySiteContact(f.planet,f.p,f.time,f.activeRecoveryMode())&&std::abs(q.y-recoveryGround(q.x,q.z))<.05;
  return std::isfinite(q.y)&&atFacility&&std::isfinite(f.fuel)&&f.fuel>=0&&f.fuel<=f.stageSpec(1).propellant&&std::isfinite(f.shield)&&f.shield>0&&f.shield<=1.;
 }
 bool busy()const{return phase==Phase::Inspection||phase==Phase::Maintenance||phase==Phase::Refuelling;}
 bool request(const Flight& f,bool crewClear){
  if(phase!=Phase::Idle||!eligible(f,crewClear))return false;
  vehicle=f.vehicle;initialFuel=f.fuel;targetFuel=f.stageSpec(1).propellant;initialShield=f.shield;transferred=elapsed=0.;phase=Phase::Inspection;return true;
 }
 void update(Flight& f,bool crewClear,double dt){
  if(!busy())return;
  if(vehicle!=f.vehicle||!eligible(f,crewClear)){phase=Phase::Interrupted;return;}
  if(!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.25);
  if(phase==Phase::Inspection){elapsed+=dt;if(elapsed>=inspectionSeconds){phase=Phase::Maintenance;elapsed=0.;}return;}
  if(phase==Phase::Maintenance){elapsed=std::min(maintenanceSeconds,elapsed+dt);f.shield=initialShield+(1.-initialShield)*(elapsed/maintenanceSeconds);if(elapsed>=maintenanceSeconds){phase=Phase::Refuelling;elapsed=0.;}return;}
  const double amount=std::min({pumpRate*dt,std::max(0.,stock),std::max(0.,targetFuel-f.fuel)});
  f.fuel+=amount;stock-=amount;transferred+=amount;
  if(targetFuel-f.fuel<1e-6){phase=Phase::Ready;++completed;}
  else if(stock<=1e-6){phase=Phase::SupplyRequired;}
 }
 double progress(const Flight& f)const{
  switch(phase){case Phase::Inspection:return std::clamp(elapsed/inspectionSeconds,0.,1.);case Phase::Maintenance:return std::clamp(elapsed/maintenanceSeconds,0.,1.);case Phase::Refuelling:case Phase::SupplyRequired:return targetFuel>initialFuel?std::clamp((f.fuel-initialFuel)/(targetFuel-initialFuel),0.,1.):1.;case Phase::Ready:return 1.;default:return 0.;}
 }
 const char* status()const{switch(phase){case Phase::Idle:return "Awaiting service request";case Phase::Inspection:return "Post-flight inspection";case Phase::Maintenance:return "Heat shield maintenance";case Phase::Refuelling:return "Transferring depot propellant";case Phase::Ready:return "Service complete - launch assembly required";case Phase::SupplyRequired:return "Stopped - depot fuel exhausted";case Phase::Interrupted:return "Service interrupted - safety interlock";}return "Unknown";}
};
}
