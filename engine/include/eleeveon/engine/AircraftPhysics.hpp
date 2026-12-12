#pragma once
#include <algorithm>
#include "eleeveon/physics/ForceLaws.hpp"
#include <cmath>
#include "WeatherSystem.hpp"
#include "PlanetaryFrame.hpp"
namespace eleeveon::engine {
// SI units; world +Y up, heading zero points +Z. Body axes right/up/forward.
struct AirVector { double x=0,y=0,z=0; AirVector operator+(AirVector b)const{return {x+b.x,y+b.y,z+b.z};} AirVector operator-(AirVector b)const{return {x-b.x,y-b.y,z-b.z};} AirVector operator*(double s)const{return {x*s,y*s,z*s};} double dot(AirVector b)const{return x*b.x+y*b.y+z*b.z;} AirVector cross(AirVector b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};} double length()const{return std::sqrt(dot(*this));} AirVector unit()const{double n=length();return n>1e-9?*this*(1/n):AirVector{};} };
struct AircraftSpec {double mass=1100, wingArea=16.2, thrust=3200, cd0=.032, induced=.055, liftSlope=4.8, zeroLift=.18, stallAngle=.27, span=10.9; AirVector inertia{1800,2400,900};};
struct AircraftInput {double throttle=0,pitch=0,roll=0,yaw=0,brake=0,flaps=0; bool assisted=false; double climbTarget=3, bankTarget=0; double turnScale=1; bool reverse=false;};
struct AircraftAir {AirVector wind{}; double groundHeight=0;};
inline AircraftAir aircraftWeather(WeatherEffects w,double heading,double groundHeight){return {{std::sin(heading)*12*w.wind,0,std::cos(heading)*12*w.wind},groundHeight};}
struct AircraftTelemetry {double airspeed=0,groundSpeed=0,verticalSpeed=0,alpha=0,density=1.225,lift=0,drag=0;bool stalled=false;};
struct AircraftPhysics {
 AircraftSpec spec{}; AirVector position{0,1.2,0},velocity{},angularMomentum{}; AirVector right{1,0,0},up{0,1,0},forward{0,0,1}; AircraftTelemetry telemetry{}; bool grounded=true, damaged=false; double accumulator=0, landingImpact=0, flapPosition=0;
 enum class Damage { None, Unknown, HardTouchdown, BankedTouchdown, NoseTouchdown, Water, Structure, ParkedAircraft };
 Damage damageCause=Damage::None; double impactAltitude=0,impactSurface=0,impactSink=0,impactBank=0;
 const char* damageLabel()const{switch(damageCause){case Damage::HardTouchdown:return "Hard touchdown";case Damage::BankedTouchdown:return "Banked touchdown";case Damage::NoseTouchdown:return "Nose-first touchdown";case Damage::Water:return "Water contact";case Damage::Structure:return "Structure collision";case Damage::ParkedAircraft:return "Parked aircraft collision";default:return "Unclassified collision";}}
 void impact(Damage cause=Damage::Unknown,double surface=0){if(damaged)return;damageCause=cause;impactAltitude=position.y;impactSurface=surface;impactSink=std::max(0.,-velocity.y);impactBank=roll();damaged=true; velocity={}; angularMomentum={};}

 double pitch()const{return std::asin(std::clamp(forward.y,-1.,1.));} double yaw()const{return std::atan2(forward.x,forward.z);} double roll()const{return std::atan2(-right.y,up.y);}
 AircraftTelemetry measure(AircraftAir air)const{AircraftTelemetry t; auto v=velocity-air.wind; t.airspeed=v.length();t.groundSpeed=std::hypot(velocity.x,velocity.z);t.verticalSpeed=velocity.y;t.density=planet::density(planet::Planet{},position.y); double f=v.dot(forward),u=v.dot(up);t.alpha=t.airspeed>.5?std::atan2(-u,f):0; double a=std::abs(t.alpha),cl=spec.zeroLift+.45*flapPosition+spec.liftSlope*std::clamp(t.alpha,-spec.stallAngle,spec.stallAngle);t.stalled=!grounded&&t.airspeed>2&&a>spec.stallAngle;if(t.stalled)cl*=std::max(.12,1-(a-spec.stallAngle)/.65);double q=::eleeveon::physics::dynamicPressure(t.density,t.airspeed);double h=std::max(0.,position.y-air.groundHeight);double ge=1-.35*std::exp(-4*h/spec.span);t.lift=q*spec.wingArea*cl;t.drag=q*spec.wingArea*(spec.cd0+.055*flapPosition+spec.induced*cl*cl*ge+(t.stalled?.3*std::min(1.,a):0));return t;}
 void step(double dt,AircraftInput input,AircraftAir air={}){stepTerrain(dt,input,air,air.groundHeight,[&](AirVector){return air.groundHeight;});}
 // The forecast elevation is only a trigger for exact contact sampling. It must
 // never be used as a collision plane before the aircraft reaches that location.
 template<class Surface> void stepTerrain(double dt,AircraftInput input,AircraftAir air,double envelope,Surface surface){if(!std::isfinite(dt)||dt<=0)return;accumulator+=std::min(dt,.25);constexpr double h=1./120.;while(accumulator+1e-10>=h){accumulator-=h;integrate(h,input,air,envelope,surface);}telemetry=measure(air);}
 private:
 // Rate-limited attitude servo; translational forces remain aerodynamic.
 void stabilize(double h, AircraftInput i, AircraftAir air){
  auto t=measure(air); auto v=velocity-air.wind;
  double heading=yaw(), nose=pitch(), bank=roll();
  double base=spec.zeroLift+.45*flapPosition;
  double q=::eleeveon::physics::dynamicPressure(t.density,t.airspeed);
  double safe=spec.stallAngle*.72;
  double rotate=1.15*std::sqrt(2*spec.mass*space::zevotuGravity/(t.density*spec.wingArea*(base+spec.liftSlope*safe)));
  double target=0, targetBank=0;
  if(grounded){
   heading+=std::clamp(i.yaw,-1.,1.)*.35*std::clamp(i.turnScale,.1,3.)*h*std::min(1.,t.groundSpeed/4.);
   if(!i.reverse && i.pitch>=0. && (i.throttle>.85 || (i.pitch>0. && i.throttle>.25)) && i.brake<.1 && t.airspeed>=rotate && t.groundSpeed>25)target=.17;
  }else{
   double gamma=std::atan2(v.y,std::hypot(v.x,v.z));
   targetBank=std::clamp(i.bankTarget+i.roll*.45*std::clamp(i.turnScale,.1,3.),-.5,.5);
   double desiredClimb=std::clamp(i.climbTarget+i.pitch*4.,-5.,5.);
   if(t.airspeed<rotate*.95)desiredClimb=std::min(desiredClimb,-1.);
   double load=std::clamp(1.+(desiredClimb-t.verticalSpeed)*.15,.65,1.35);
   double cl=spec.mass*space::zevotuGravity*load/(std::max(100.,q)*spec.wingArea*std::max(.75,std::cos(bank)));
   double alpha=std::clamp((cl-base)/spec.liftSlope,-.10,safe);
   if(t.stalled){alpha=std::min(alpha,safe*.6);targetBank=0;}
   target=std::clamp(gamma+alpha,-.55,.45);
   heading+=space::zevotuGravity*std::tan(bank)/std::max(20.,t.airspeed)*h;
   // Align nose with air-relative flight path, avoiding divergent sideslip.
   if(t.airspeed>10){double track=std::atan2(v.x,v.z);heading+=std::clamp(std::remainder(track-heading,6.283185307179586)*1.5,-.5,.5)*h;}
   heading+=std::clamp(i.yaw,-1.,1.)*.15*std::clamp(i.turnScale,.1,3.)*h;
  }
  nose+=std::clamp((target-nose)*5.,-.55,.55)*h;
  bank+=std::clamp((targetBank-bank)*5.,-.8,.8)*h;
  if(grounded)bank=0;
  forward={std::sin(heading)*std::cos(nose),std::sin(nose),std::cos(heading)*std::cos(nose)};
  AirVector levelRight{std::cos(heading),0,-std::sin(heading)};
  auto levelUp=forward.cross(levelRight).unit();
  right=levelRight*std::cos(bank)-levelUp*std::sin(bank);
  up=forward.cross(right).unit(); angularMomentum={};
 }
 template<class Surface> void integrate(double h,AircraftInput i,AircraftAir& air,double envelope,Surface surface){if(damaged)return; flapPosition+=std::clamp(std::clamp(i.flaps,0.,1.)-flapPosition,-h*.5,h*.5); if(grounded && i.brake>=0.95 && velocity.length()<0.5){double heading=yaw();position.y=air.groundHeight+1.2;velocity={};angularMomentum={};forward={std::sin(heading),0,std::cos(heading)};right={std::cos(heading),0,-std::sin(heading)};up={0,1,0};return;} if(i.assisted) stabilize(h,i,air); auto t=measure(air);auto v=velocity-air.wind;auto flow=v.unit();auto liftDir=(up-flow*up.dot(flow)).unit();double throttle=std::clamp(i.throttle,0.,1.);auto force=forward*(spec.thrust*throttle*(grounded&&i.reverse?-0.45:1.))+liftDir*t.lift-flow*t.drag+AirVector{0,-spec.mass*space::zevotuGravity,0};double side=v.dot(right);force=force-right*(side*std::abs(side)*.7);double floor=air.groundHeight+1.2;
 if(grounded){auto lateral=AirVector{right.x,0,right.z}.unit();force=force-lateral*(velocity.dot(lateral)*spec.mass*3.);double normal=std::max(0.,-force.y);auto horizontal=AirVector{velocity.x,0,velocity.z};double resistance=normal*(.025+.65*std::clamp(i.brake,0.,1.));if(horizontal.length()>.01)force=force-horizontal.unit()*std::min(resistance,horizontal.length()*spec.mass/h);else {auto hf=AirVector{force.x,0,force.z};force=force-hf.unit()*std::min(resistance,hf.length());}}
 velocity=velocity+force*(h/spec.mass);if(grounded&&i.reverse){double backwards=velocity.dot(forward);if(backwards< -3.)velocity=velocity+forward*(-3.-backwards);}position=position+velocity*h;if(grounded||position.y<=std::max(envelope,air.groundHeight)+20.){air.groundHeight=surface(position);floor=air.groundHeight+1.2;}if(position.y<=floor || (grounded && (t.groundSpeed<25. || force.y<=0))){if(!grounded){landingImpact=std::max(0.,-velocity.y);if(landingImpact>5.5)impact(Damage::HardTouchdown,air.groundHeight);else if(std::abs(roll())>.35)impact(Damage::BankedTouchdown,air.groundHeight);else if(pitch()<-.15)impact(Damage::NoseTouchdown,air.groundHeight);}position.y=floor;velocity.y=0;grounded=true;}else grounded=false;
 if(i.assisted)return;
 double authority=std::min(2.,t.airspeed*t.airspeed/900.);double p=std::clamp(i.pitch,-1.,1.);if(grounded && t.groundSpeed<25.)p=0;double unusedPitch=p,r=grounded?0.:std::clamp(i.roll,-1.,1.),y=std::clamp(i.yaw,-1.,1.);AirVector rates{angularMomentum.x/spec.inertia.x,angularMomentum.y/spec.inertia.y,angularMomentum.z/spec.inertia.z};AirVector torque{authority*(-2200*p+1200*t.alpha)-3200*rates.x,authority*(1300*y+150*side)-3000*rates.y,authority*(-1500*r+1800*roll())-2400*rates.z};if(grounded){torque.y=-3000*rates.y;torque.y+=2200*y*std::min(1.,t.groundSpeed/3.);if(pitch()>.18&&torque.x<0)torque.x=0;if(pitch()<-.03&&torque.x>0)torque.x=0;torque.z+=3000*roll();}angularMomentum=angularMomentum+torque*h;rates={angularMomentum.x/spec.inertia.x,angularMomentum.y/spec.inertia.y,angularMomentum.z/spec.inertia.z};auto omega=right*rates.x+up*rates.y+forward*rates.z;forward=(forward+omega.cross(forward)*h).unit();right=(right+omega.cross(right)*h).unit();up=forward.cross(right).unit();right=up.cross(forward).unit();if(grounded){double heading=yaw();double nose=t.groundSpeed<25.?0.:std::clamp(pitch(),0.,0.17);forward={std::sin(heading)*std::cos(nose),std::sin(nose),std::cos(heading)*std::cos(nose)};right={std::cos(heading),0,-std::sin(heading)};up=forward.cross(right).unit();angularMomentum.z=0;if(t.groundSpeed<25.)angularMomentum.x=0;}}
};
}
