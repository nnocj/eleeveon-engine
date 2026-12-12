#pragma once
#include "IntercontinentalFlight.hpp"
#include "RunwayAerodynamics.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Guided approach and flare with force-based rollout. Not a full free-flight
// aerodynamic landing controller; no main-world player transfer.
struct RunwayArrival {
 enum class Phase {Idle, Reposition, Final, Rollout, Taxi, Parked, Rejected, EmergencyStopped};
 Phase phase=Phase::Idle; const char* reason="No arrival requested";
 Geo start{},fix{},touch{},end{}; double length=0,progress=0,landingSpeed=0,touchdownSink=0,rollDistance=0;RunwayForces forces{};ApproachForces approach{}; int airport=-1, direction=1;bool emergencyRollout=false;double emergencyHeading=0;
 std::array<Geo,5> taxi{}; size_t leg=0,count=0;
 static Geo local(int airport,double x,double z){return airport==0?atlasToGeo(Planet{},x,z,aerospaceRunwayElevation):infrastructure::at(infrastructure::sites[airport-1],x,z);}
 static double width(int a){return a==0?aerospaceRunwayWidth:infrastructure::runwayWidth;}
 static bool pavement(int a,Geo g){if(a==0){auto p=geoToAtlas(Planet{},g);return aerospacePavement(float(p.x),float(p.z));}auto s=infrastructure::sites[a-1];auto p=infrastructure::local(s,g);for(auto r:infrastructure::surfaces(s))if(r.kind!=infrastructure::Kind::Road&&r.contains(p))return true;return false;}
 static bool onRunway(int a,Geo g){if(a==0){auto p=geoToAtlas(Planet{},g);return std::abs(p.x-aerospaceRunwayX)<=aerospaceRunwayWidth*.5&&p.z>=aerospaceRunwayNorth&&p.z<=aerospaceRunwaySouth;}auto site=infrastructure::sites[a-1];auto p=infrastructure::local(site,g);return std::abs(p.x-infrastructure::runwayX)<=infrastructure::runwayWidth*.5&&std::abs(p.z)<=site.runwayLength*.5;}
 bool active()const{return phase==Phase::Reposition||phase==Phase::Final||phase==Phase::Rollout||phase==Phase::Taxi;}
 const char* label()const{switch(phase){case Phase::Reposition:return "Repositioning to approach fix";case Phase::Final:return "Runway aligned descent";case Phase::Rollout:return "Runway braking";case Phase::Taxi:return "Taxi to apron";case Phase::Parked:return "Parked - arrival preview complete";case Phase::EmergencyStopped:return "Emergency runway stop - recovery clearance required";case Phase::Rejected:return reason;default:return "Arrival hold";}}
 bool reject(const char* r){reason=r;phase=Phase::Rejected;return false;}
 bool begin(const Flight& f){if(f.state!=State::ArrivalHold||f.route.to<0||f.route.to>=airportCount)return reject("No verified destination runway");airport=f.route.to;auto p=profile(f.route.type);landingSpeed=f.route.type==Class::PrivateProp?30:f.route.type==Class::PrivateJet?56:70;double ground=airports()[airport].location.alt;landingSpeed=approachSpeed(f.route.type,f.fuel,ground,landingSpeed);if(f.location.alt<ground+1000)return reject("Insufficient altitude for preview approach");
  const double cx=airport==0?aerospaceRunwayX:infrastructure::runwayX,cz=airport==0?aerospaceRunwayCenter:0,half=airports()[airport].runway/2;
  double glide=(f.location.alt-ground)/std::tan(3*pi/180);double best=std::numeric_limits<double>::infinity();bool found=false;
  for(int dir:{1,-1}){Geo t=local(airport,cx,cz-dir*(half-300));Geo fx=advance(t,dir>0?0:pi,glide);fx.alt=f.location.alt;double reposition=global::distance(f.location,fx);bool safe=true;
   // Check the entire planned descent and reposition route before leaving hold.
   for(int i=0;i<256&&safe;++i){double u=double(i)/256;auto g=global::interpolate(fx,t,u);double remain=glide*(1-u);g.alt=ground+flareHeight(remain);if(!pavement(airport,g)&&g.alt<geography(g).elevation+std::min(150.,remain*.03))safe=false;auto q=global::interpolate(f.location,fx,u);if(q.alt<geography(q).elevation+150)safe=false;}
   double stop=stoppingDistance(f.route.type,f.fuel,ground,landingSpeed+2);if(stop+450>2*half)safe=false;
   double estimate=(reposition/p.cruise+glide/((p.cruise+landingSpeed)*.5)+600)*p.burn;if(f.fuel<estimate+f.reserveFuel())safe=false;
   if(safe&&reposition<best){best=reposition;fix=fx;touch=t;direction=dir;found=true;}}
  if(!found)return reject("No terrain- and fuel-checked approach; remain in hold");start=f.location;progress=0;length=global::distance(start,fix);phase=Phase::Reposition;return true;
 }
 bool consume(Flight& f,double dt,double flow){double use=flow*dt;if(f.fuel<use){phase=Phase::Rejected;reason="Insufficient fuel for arrival";return false;}f.fuel-=use;f.elapsed+=dt;return true;}
 void segment(Geo a,Geo b){start=a;end=b;progress=0;length=global::distance(a,b);}
 void prepareTaxi(const Flight& f){double cx=airport==0?aerospaceRunwayX:infrastructure::runwayX,cz=airport==0?aerospaceRunwayCenter:0,half=airports()[airport].runway/2;double exit=airport==0?aerospaceRunwayCenter:direction*(half-80);double tx=airport==0?aerospaceTaxiX:infrastructure::taxiX;
  taxi[0]=local(airport,cx,exit);taxi[1]=local(airport,tx,exit);taxi[2]=local(airport,tx,airport==0?aerospaceStandZ:0);taxi[3]=local(airport,airport==0?aerospaceStandX:-620,airport==0?aerospaceStandZ:0);count=4;leg=0;segment(f.location,taxi[0]);phase=Phase::Taxi;}
 void step(Flight& f,double seconds){if(!std::isfinite(seconds)||seconds<=0||!active())return;auto p=profile(f.route.type);seconds=std::min(seconds,240.);while(seconds>1e-9&&active()){double dt=std::min(.25,seconds);seconds-=dt;auto old=f.location;Geo next=old;double flow=p.burn;
   if(phase==Phase::Reposition||phase==Phase::Final){Geo goal=phase==Phase::Reposition?fix:touch;double remaining=std::max(0.,length-progress);double target=phase==Phase::Reposition?p.cruise:landingSpeed+(p.cruise-landingSpeed)*std::clamp(remaining/35000.,0.,1.);if(phase==Phase::Final){approach=approachForces(f.route.type,f.fuel,old.alt,f.speed,target,flareSlope(remaining),remaining);if(approach.liftLimited){reject("Insufficient lift for guided final approach");break;}f.speed=std::max(0.,f.speed+approach.acceleration*dt);}else f.speed+=std::clamp(target-f.speed,-2*dt,2*dt);progress=std::min(length,progress+f.speed*dt);next=global::interpolate(start,goal,length>1e-8?progress/length:1);if(phase==Phase::Final)next.alt=touch.alt+flareHeight(std::max(0.,length-progress));flow=p.burn*std::clamp(std::pow(f.speed/p.cruise,1.5),.25,1.);if(!pavement(airport,next)&&next.alt<geography(next).elevation+std::min(150.,global::distance(next,touch)*.03)){reject("Terrain clearance lost - approach stopped");break;}if(progress>=length){if(phase==Phase::Reposition){segment(fix,touch);phase=Phase::Final;}else{if(!onRunway(airport,next)||f.speed>landingSpeed+2){reject("Unsafe runway contact");break;}touchdownSink=f.speed*flareSlope(0);if(touchdownSink>2.0){reject("Excessive touchdown sink rate");break;}rollDistance=0;phase=Phase::Rollout;}}}
   else if(phase==Phase::Rollout){forces=runwayForces(f.route.type,f.fuel,touch.alt,f.speed,1.,1.1,0.,1.,true);double v=std::max(0.,f.speed+forces.acceleration*dt);double move=(v+f.speed)*.5*dt;rollDistance+=move;next=advance(old,emergencyRollout?emergencyHeading:(direction>0?pi:0),move);next.alt=touch.alt;f.speed=v;flow=emergencyRollout?0:p.burn*.12;if(rollDistance>airports()[airport].runway-350||!onRunway(airport,next)){reject("Runway overrun");break;}if(v<.01){if(emergencyRollout){phase=Phase::EmergencyStopped;f.speed=0;}else prepareTaxi(Flight{f.route,next});}}
   else if(phase==Phase::Taxi){f.speed=std::min(6.,f.speed+dt);progress=std::min(length,progress+f.speed*dt);next=global::interpolate(start,end,length>1e-8?progress/length:1);flow=p.burn*.08;if(!pavement(airport,next)){reject("Taxi route left airport pavement");break;}if(progress>=length){if(++leg==count){phase=Phase::Parked;f.speed=0;}else segment(next,taxi[leg]);}}
   if(!consume(f,dt,flow))break;double d=global::distance(old,next);if(d>1e-6)f.heading=chart::bearing(old,next)*pi/180;f.travelled+=d;f.location=next;
  }}
};
}
