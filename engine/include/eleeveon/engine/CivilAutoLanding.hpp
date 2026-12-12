#pragma once
#include "CivilLandingGuidance.hpp"
#include <cstring>
namespace eleeveon::engine {
// Runway-relative autopilot; aircraft position is always integrated by AircraftPhysics.
struct CivilAutoLanding {
 enum Phase {Off,Intercept,Final,Rollout,Stopped,Abort};
 Phase phase=Off; planet::Geo centre{}; const char* airport=""; double length=0,width=0,dir=1,gate=0; int retries=0; bool joinSide=false;
 bool active()const{return phase==Intercept||phase==Final||phase==Rollout;}
 const char* label()const{switch(phase){case Intercept:return "AUTO LAND: intercept / descent";case Final:return "AUTO LAND: final approach";case Rollout:return "AUTO LAND: runway braking";case Stopped:return "AUTO LAND: stopped on runway";case Abort:return "AUTO LAND: unavailable / cancelled";default:return "Shift+L: auto land";}}
 bool start(const AircraftPhysics& a,planet::Geo here,AircraftAir air,double civilElevation,const char* preferred=nullptr){
  using namespace planet;*this={};if(a.grounded||a.damaged){phase=Abort;return false;}double best=150000.;
  auto consider=[&](const char* n,Geo c,double l,double w){double d=global::distance(here,c);if(d>=best||(preferred&&*preferred&&std::strcmp(n,preferred)!=0))return;best=d;airport=n;centre=c;length=l;width=w;};
  for(auto ap:aviation_global::airports())consider(ap.name,ap.location,ap.runway,ap.sharedUse?aerospaceRunwayWidth:infrastructure::runwayWidth);
  consider("Averon Civil Airport",atlasToGeo(Planet{},runwayX,runwayCenter,civilElevation),runwayLength,runwayWidth);
  if(length<1000){phase=Abort;return false;}auto p=coords(here);dir=p.z<=0?1.:-1.;if(std::abs(p.z)<1000)dir=a.forward.z>=0?1.:-1.;
  gate=std::clamp(std::max(3500.,CivilLandingGuidance::descentDistance(a.position.y,centre.alt,a.measure(air).groundSpeed)*.4),3500.,50000.);phase=Intercept;return true;
 }
 planet::Vec coords(planet::Geo here)const{using namespace planet;return frame(Planet{},centre).local(position(Planet{},{here.lat,here.lon,centre.alt}));}
 double touchdown()const{return -length*.5+std::min(350.,length*.15);}
 template<class Floor> AircraftInput update(const AircraftPhysics& a,planet::Geo here,AircraftAir air,Floor floor,bool hazard=false){
  using namespace planet;AircraftInput i{};i.assisted=true;auto t=a.measure(air);auto p=coords(here);double along=dir*p.z,d=touchdown()-along,err=std::remainder((dir>0?0.:pi)-a.yaw(),2*pi);double agl=a.position.y-centre.alt;
  auto speed=[&](double v){i.throttle=std::clamp(t.drag/a.spec.thrust+(v-t.airspeed)*.10,0.,1.);};
  auto steer=[&](double h){i.bankTarget=std::clamp(std::remainder(h-a.yaw(),2*pi)*.85,-.43,.43);};
  auto go=[&](){phase=Intercept;gate=std::max(3500.,gate);++retries;joinSide=true;i.throttle=1;i.climbTarget=4;i.bankTarget=0;i.flaps=.5;};
  if(a.damaged){phase=Abort;return i;}if(!active()){i.brake=phase==Stopped?1:0;return i;}
  if(a.grounded){if(phase==Final&&std::abs(p.x)<width*.5-a.spec.span*.5&&along>=-length*.5&&along<=length*.5)phase=Rollout;else if(phase!=Rollout){phase=Abort;i.brake=1;return i;}}
  if(phase==Rollout){i.brake=1;i.yaw=std::clamp(std::remainder(std::atan2(-p.x,dir*40.)-a.yaw(),2*pi)*2.,-1.,1.);if(t.groundSpeed<.5)phase=Stopped;else if(std::abs(p.x)>width*.5||along>length*.5)phase=Abort;return i;}
  if(t.stalled||t.airspeed<27){i.throttle=1;i.climbTarget=-1;return i;}
  // Check actual ground ahead, not the aircraft altitude datum.
  double high=air.groundHeight;double course=std::atan2(a.velocity.x,-a.velocity.z);for(double k:{1.,2.,4.})high=std::max(high,floor(aviation_global::advance(here,course,std::max(30.,t.groundSpeed)*k)));
  if(phase==Intercept){double gz=dir*(touchdown()-gate);double dz=gz-p.z,dx=-p.x;double dist=std::hypot(dx,dz);
   if(along>touchdown()-gate+500&&std::abs(p.x)<750)joinSide=true;
   if(joinSide){double side=p.x>=0?1.:-1.;dx=side*1500-p.x; if(std::abs(p.x)>1250)joinSide=false;}
   steer(std::atan2(dx,dz));speed(44);i.flaps=.5;double target=std::max({centre.alt+gate*.0524+1.2,high+100.,centre.alt+100.});i.climbTarget=std::clamp((target-a.position.y)*.06,-4.,4.);
   if(!joinSide&&d>700&&d<gate+1200&&std::abs(p.x)<35&&std::abs(err)<.20&&agl<d*.075+30&&agl>d*.025){phase=Final;}
   else if(dist<500&&!joinSide){steer(std::atan2(-p.x,dir*900.));}
   return i;
  }
  if(hazard&&agl<150){go();return i;}
  if(d< -150&&agl>8){go();return i;}
  if(d<250&&(std::abs(p.x)>width*.5-a.spec.span*.5-2||std::abs(err)>.23)){go();return i;}
  double target=centre.alt+1.2+std::max(0.,d)*.0524;
  if(d>350&&high>centre.alt+8&&high+30>target){go();return i;}
  double heading=std::atan2(-p.x,dir*std::max(70.,std::min(300.,d)));double cross=air.wind.x*std::cos(heading)-air.wind.z*std::sin(heading);steer(heading-std::asin(std::clamp(cross/std::max(30.,t.airspeed),-.3,.3)));
  i.flaps=1.;speed(std::max(34.,1.25*std::sqrt(2*a.spec.mass*space::zevotuGravity/(t.density*a.spec.wingArea*(a.spec.zeroLift+.45+a.spec.liftSlope*a.spec.stallAngle*.72)))));
  i.climbTarget=std::clamp((target-a.position.y)*.12-(d>60?1.8:.65),-4.,3.);return i;
 }
};
}
