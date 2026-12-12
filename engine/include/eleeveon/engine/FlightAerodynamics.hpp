#pragma once
#include "PlanetaryFrame.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::planet::aviation_global {
enum class Class { Passenger, Cargo, PrivateJet, PrivateProp };
// Provisional point-mass performance envelopes, SI units. No claim of type certification.
struct AeroSpec {double emptyMass,wingArea,cd0,induced,clMax,clSlope,seaThrust,propPower;};
inline constexpr AeroSpec aeroSpec(Class c){switch(c){
 case Class::Passenger:return {155000,540,.019,.045,1.45,5.2,800000,0};
 case Class::Cargo:return {180000,600,.021,.046,1.48,5.1,900000,0};
 case Class::PrivateJet:return {24000,95,.022,.048,1.5,5.2,120000,0};
 default:return {1000,16.5,.027,.055,1.55,5.0,0,180000};}}
inline double densityAt(double altitude){Planet p;return pressure(p,altitude)/(287.05*airTemperature(p,std::max(0.,altitude)));}
inline double gravityAt(double altitude){Planet p;return p.mu()/std::pow(p.radius+std::max(0.,altitude),2);}
inline double availableThrust(AeroSpec s,double rho,double speed){double ratio=std::clamp(rho/1.225,0.,1.);return s.propPower>0?.8*s.propPower*std::pow(ratio,.8)/std::max(25.,speed):s.seaThrust*std::pow(ratio,.65);}
inline double stallSpeed(AeroSpec s,double mass,double altitude,double bank=0){return std::sqrt(2*mass*gravityAt(altitude)/(std::max(.001,densityAt(altitude))*s.wingArea*s.clMax*std::max(.25,std::cos(bank))));}
inline double trimDrag(AeroSpec s,double mass,double altitude,double speed){double q=.5*densityAt(altitude)*speed*speed*s.wingArea;double cl=mass*gravityAt(altitude)/std::max(1.,q);return q*(s.cd0+s.induced*cl*cl);}
struct AeroState {bool ready=false,stall=false,overspeed=false,engineEnabled=true,directPitch=false;double flap=0,pitchCommand=0;double bank=0,gamma=0,alpha=0,throttle=0,lift=0,drag=0,thrust=0,load=1,rho=0,stallVelocity=0,vertical=0;};
struct AeroMotion {double speed=0,headingDelta=0,horizontal=0,vertical=0,burn=0;};
// Coordinated turn and flight-path dynamics: lift acts normal to velocity,
// thrust/drag and gravity act along it. The pilot commands bank and flight path
// through a rate-limited assisted controller, not arbitrary heading/altitude jumps.
inline AeroMotion aeroStep(AeroState& a,Class type,double fuel,double capacity,double cruise,double cruiseAlt,double maxSpeed,double nominalBurn,double speed,double altitude,double headingError,bool automatic,double turn,double climb,double power,double dt){
 auto s=aeroSpec(type);double mass=s.emptyMass+std::max(0.,fuel),g=gravityAt(altitude),rho=densityAt(altitude),v=std::max(1.,speed),q=.5*rho*v*v*s.wingArea;
 double maxT=availableThrust(s,rho,v);double trim=trimDrag(s,mass,altitude,v);
 if(!a.ready){a.ready=true;a.throttle=std::clamp(trim/std::max(1.,maxT),0.,1.);a.pitchCommand=mass*g/std::max(1.,q*s.clSlope);}
 bool powered=a.engineEnabled&&fuel>0;
 double flap=std::clamp(a.flap,0.,1.),maxCL=s.clMax+1.05*flap;
 // The clean best-glide lift coefficient maximizes L/D in the parabolic drag model.
 double bestCL=std::min(maxCL*.85,std::sqrt((s.cd0+.025*flap)/s.induced));
 double bestSpeed=std::sqrt(2*mass*g/(std::max(.001,rho)*s.wingArea*bestCL));
 double goalBank=automatic?std::clamp(std::atan(v*std::clamp(headingError*.6,-.025,.025)/g),-.43,.43):std::clamp(turn,-1.,1.)*.43;
 if(automatic&&v<stallSpeed(s,mass,altitude,goalBank)*1.15)goalBank*=.35;
 a.bank+=std::clamp(goalBank-a.bank,-.18*dt,.18*dt);
 double goalVertical=automatic?std::clamp((cruiseAlt-altitude)*.15,-8.,8.):std::clamp(climb,-1.,1.)*(type==Class::PrivateProp?4.5:8.);
 if(automatic&&v<stallSpeed(s,mass,altitude,a.bank)*1.08)goalVertical=std::min(goalVertical,-3.);
 if(automatic&&!powered){
  // Speed feedback controls glide path rather than trying to hold cruise altitude.
  goalVertical=std::min(-.5,-v*(s.cd0+.025*flap+s.induced*bestCL*bestCL)/bestCL+std::clamp((v-bestSpeed)*.65,-v*.10,v*.10));
 }
 double goalGamma=std::asin(std::clamp(goalVertical/v,-.25,.25));
 double desiredNormal=std::clamp((goalGamma-a.gamma)*.85,-.12,.12)*v;
 double requestedCL=(mass*(g*std::cos(a.gamma)+desiredNormal))/std::max(1.,q*std::cos(a.bank));
 if(!automatic&&a.directPitch){
  a.pitchCommand=std::clamp(a.pitchCommand+std::clamp(climb,-1.,1.)*.12*dt,-.45,.45);
  requestedCL=(a.pitchCommand-a.gamma)*s.clSlope;
 }else a.pitchCommand=a.gamma+std::clamp(requestedCL,-.5,maxCL)/s.clSlope;
 a.stall=requestedCL>maxCL; // lift demand exceeds the configured wing critical coefficient
 double cl=std::clamp(requestedCL,-.5,maxCL);
 if(a.stall)cl=maxCL*std::max(.65,1.-.22*(requestedCL/maxCL-1.));
 a.alpha=(!automatic&&a.directPitch)?a.pitchCommand-a.gamma:cl/s.clSlope; a.lift=q*cl; a.drag=q*(s.cd0+s.induced*cl*cl+.025*flap+(a.stall?.035:0));
 a.load=a.lift/(mass*g);a.rho=rho;a.stallVelocity=stallSpeed(s,mass,altitude,a.bank)*std::sqrt(s.clMax/maxCL);a.overspeed=v>maxSpeed;
 if(automatic){double target=std::min(maxSpeed,std::max(cruise,a.stallVelocity*1.15));a.throttle=std::clamp((a.drag+mass*g*std::sin(a.gamma)+mass*(target-v)*.35)/std::max(1.,maxT),0.,1.);}
 else a.throttle=std::clamp(a.throttle+std::clamp(power,-1.,1.)*.12*dt,0.,1.);
 // Overspeed protection removes engine power; drag and gravity still determine acceleration.
 if(a.overspeed||!powered)a.throttle=0;
 a.thrust=maxT*a.throttle;
 double acceleration=(a.thrust-a.drag)/mass-g*std::sin(a.gamma);
 double nextV=std::max(0.,v+acceleration*dt);
 double gammaRate=(a.lift*std::cos(a.bank)/mass-g*std::cos(a.gamma))/v;
 double nextGamma=std::clamp(a.gamma+gammaRate*dt,-pi/2+.01,pi/2-.01);
 double midV=(v+nextV)*.5,midGamma=(a.gamma+nextGamma)*.5;
 double yawRate=a.lift*std::sin(a.bank)/(mass*std::max(1.,midV*std::cos(midGamma)));
 a.gamma=nextGamma;a.vertical=nextV*std::sin(nextGamma);
 // Reference cruise consumption is calibrated at full fuel load; actual flow
 // varies with thrust, with a nonzero engine-idle floor.
 double reference=trimDrag(s,s.emptyMass+capacity,cruiseAlt,cruise);
 double flow=nominalBurn*(.06+.94*a.thrust/std::max(1.,reference));
 return {nextV,yawRate*dt,midV*std::cos(midGamma)*dt,midV*std::sin(midGamma)*dt,powered?flow*dt:0.};
}
}
