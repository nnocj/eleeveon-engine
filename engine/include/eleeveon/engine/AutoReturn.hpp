#pragma once
#include "AircraftPhysics.hpp"
#include "FacilityLayout.hpp"
namespace eleeveon::engine {
struct AutoReturn {
 enum Phase {Off, Return, Final, Rollout, Taxi, Parked, Abort};
 Phase phase=Off; int waypoint=0; double cruise=0; double taxiExit=0;
 bool active() const {return phase>=Return&&phase<=Taxi;}
 const char* label() const {switch(phase){case Return:return "ART: Returning / aligning";case Final:return "ART: Final approach";case Rollout:return "ART: Braking";case Taxi:return "ART: Taxi to apron";case Parked:return "ART: Parked";case Abort:return "ART: Aborted - manual control";default:return "L: Auto return";}}
 void start(const AircraftPhysics& a,double runwayHeight){phase=Return;cruise=runwayHeight+100;waypoint=0;}
 AircraftInput update(const AircraftPhysics& a,AircraftAir air,double runwayHeight,double clearance){
  AircraftInput i{};i.assisted=true;auto t=a.measure(air);double x=a.position.x,z=a.position.z;
  auto angle=[](double v){return std::remainder(v,6.283185307179586);};
  auto steer=[&](double heading){i.bankTarget=std::clamp(angle(heading-a.yaw())*.8,-.45,.45);};
  auto speed=[&](double target){i.throttle=std::clamp(t.drag/a.spec.thrust+(target-t.airspeed)*.10,0.,1.);};
  if(a.damaged){phase=Abort;return i;}
  if(!a.grounded && (phase==Return||phase==Final) && (t.stalled||t.airspeed<26)){phase=Return;cruise=std::max(cruise,clearance+100);i.throttle=1;i.climbTarget=-1;i.bankTarget=0;return i;}
  if(a.grounded && (phase==Return||phase==Final)){if(phase==Final&&std::abs(x-runwayX)<runwayWidth/2-a.spec.span/2-2&&z>=runwayNorth&&z<=runwaySouth)phase=Rollout;else{phase=Abort;return i;}}
  if(phase==Return){double gate=runwayNorth-1400;double dx=runwayX-x,dz=gate-z;double dist=std::hypot(dx,dz);steer(std::atan2(dx,dz));speed(43);i.climbTarget=std::clamp((std::max(runwayHeight+100,clearance+100)-a.position.y)*.08,-3.,4.);if(z<runwayNorth-650&&std::abs(dx)<25&&std::abs(angle(a.yaw()))<.15&&a.position.y<runwayHeight+std::max(0.,touchdownZ-z)*.0524+25){phase=Final;}else if(dist<350){steer(std::atan2(dx,900.));}return i;}
  if(phase==Final){double d=touchdownZ-z;double target=runwayHeight+1.2+std::max(0.,d)*.0524;steer(std::atan2(runwayX-x, std::max(70.,std::min(250.,d)))-std::asin(std::clamp(air.wind.x/std::max(30.,t.airspeed),-.3,.3)));i.flaps=1;speed(std::max(34.,1.25*std::sqrt(2*a.spec.mass*space::zevotuGravity/(t.density*a.spec.wingArea*(a.spec.zeroLift+.45+a.spec.liftSlope*a.spec.stallAngle*.72)))));i.climbTarget=std::clamp((target-a.position.y)*.12- (d>60?1.8:.65),-4.,3.);if(d>350&&clearance>runwayHeight+5&&clearance+15>target){phase=Return;cruise=std::max(cruise,clearance+100);i.climbTarget=4;i.throttle=1;}if(z>runwaySouth-250|| (d<200&&(std::abs(x-runwayX)>runwayWidth/2-a.spec.span/2-2||std::abs(std::atan2(a.velocity.x,a.velocity.z))>.12))){phase=Return;i.climbTarget=4;i.throttle=1;}return i;}
  if(phase==Rollout){i.brake=1;i.yaw=std::clamp(angle(std::atan2(runwayX-x,35.)-a.yaw())*2.,-1.,1.);if(t.groundSpeed<1){phase=Taxi;waypoint=0;taxiExit=z<runwayZ-10?runwayZ:southExit;}return i;}
  if(phase==Taxi){if(!a.grounded||!airportPavement(x,z)){phase=Abort;i.brake=1;return i;}double tx[]={runwayX,runwayX-35,runwayX-35,playerStandX};double tz[]={taxiExit,taxiExit,runwayZ,playerStandZ};double dx=tx[waypoint]-x,dz=tz[waypoint]-z;double dist=std::hypot(dx,dz);if(dist<5){if(++waypoint==4){phase=Parked;i.brake=1;return i;}dx=tx[waypoint]-x;dz=tz[waypoint]-z;}double err=angle(std::atan2(dx,dz)-a.yaw());i.yaw=std::clamp(err*2.,-1.,1.);i.throttle=t.groundSpeed<2.5?.25:0.;i.brake=t.groundSpeed>3?.5:0.;return i;}
  i.brake=1;return i;
 }
};
}
