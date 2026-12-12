#pragma once
#include "IntercontinentalArrival.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Automatic departure preview: force-based runway roll, guided climb.
// No main-scene aircraft is spawned.
struct RunwayDeparture {
 enum class Phase {Idle, Taxi, Roll, Climb, Complete, Rejected};
 struct Envelope {double rotation,acceleration,climb,airAcceleration;};
 static constexpr Envelope envelope(Class c){switch(c){case Class::Passenger:return {75,2.0,12,2};case Class::Cargo:return {78,1.9,11,2};case Class::PrivateJet:return {58,2.1,12,2};default:return {34,1.7,5,1};}}
 Phase phase=Phase::Idle; const char* reason="No departure requested";
 int airport=-1,direction=1; std::array<Geo,5> taxi{}; size_t count=0,leg=0;
 Geo start{},end{};double length=0,progress=0,ground=0,rollDistance=0,runwayAvailable=0,rotation=0; RunwayForces forces{};
 bool active()const{return phase==Phase::Taxi||phase==Phase::Roll||phase==Phase::Climb;}
 const char* label()const{switch(phase){case Phase::Taxi:return "Taxi to departure threshold";case Phase::Roll:return "Take-off roll";case Phase::Climb:return "Initial climb";case Phase::Complete:return "Departure complete";case Phase::Rejected:return reason;default:return "Departure planning";}}
 static double allowance(Plan p){return profile(p.type).burn*1800.;}
 static double dispatchFuel(Plan p){return p.requiredFuel+allowance(p);}
 bool reject(Flight& f,const char* why){reason=why;phase=Phase::Rejected;f.state=State::Departure;return false;}
 void segment(Geo a,Geo b){start=a;end=b;length=global::distance(a,b);progress=0;}
 bool init(Flight& f,Plan p,int dir){*this={};if(!p.valid||p.from<0||p.from>=airportCount||!f.begin(p))return reject(f,"Invalid departure plan");airport=p.from;direction=dir;auto a=airports()[airport];auto e=envelope(p.type);ground=a.location.alt;double half=a.runway*.5;runwayAvailable=a.runway-160.;if(e.rotation*e.rotation/(2*e.acceleration)+100>runwayAvailable)return reject(f,"Insufficient take-off distance");if(dispatchFuel(p)>profile(p.type).capacity)return reject(f,"Insufficient fuel capacity including departure allowance");f.fuel=dispatchFuel(p);rotation=rotationSpeed(p.type,f.fuel,ground,e.rotation);f.state=State::Departure;f.speed=0;f.elapsed=f.travelled=0;double cx=airport==0?aerospaceRunwayX:infrastructure::runwayX,cz=airport==0?aerospaceRunwayCenter:0,threshold=cz-dir*(half-80);
  auto at=[&](double x,double z){return RunwayArrival::local(airport,x,z);};
  if(airport==0){f.location=at(aerospaceStandX,aerospaceStandZ);taxi[0]=at(cx,aerospaceStandZ);taxi[1]=at(cx,threshold);count=2;}
  else{f.location=at(-620,0);taxi[0]=at(infrastructure::taxiX,0);taxi[1]=at(infrastructure::taxiX,threshold);taxi[2]=at(cx,threshold);count=3;}
  segment(f.location,taxi[0]);f.heading=chart::bearing(f.location,taxi[0])*pi/180;phase=Phase::Taxi;return true;
 }
 static bool clear(int a,Geo g,double ground){if(RunwayArrival::pavement(a,g))return g.alt>=ground-.01;double clearance=std::min(150.,std::max(1.,(g.alt-ground)*.25));if(g.alt<geography(g).elevation+clearance)return false;if(auto site=infrastructure::nearby(g)){auto q=infrastructure::local(*site,g);for(auto b:infrastructure::structures())if(b.contains(q,5)&&g.alt<site->centre.alt+b.h+10)return false;}return true;}
 void step(Flight& f,double seconds){if(!active()||!std::isfinite(seconds)||seconds<=0)return;seconds=std::min(seconds,240.);auto p=profile(f.route.type);auto e=envelope(f.route.type);while(seconds>1e-9&&active()){
  double dt=std::min(.25,seconds);seconds-=dt;auto old=f.location;Geo next=old;double v=f.speed,heading=f.heading,flow=p.burn;bool nextLeg=false,lift=false,done=false;
  if(phase==Phase::Taxi){double remain=std::max(0.,length-progress);v=std::min({6.,v+dt,std::sqrt(2.*1.5*remain)});double move=std::min(remain,std::max(.05,v)*dt);progress+=move;next=global::interpolate(start,end,length>1e-9?progress/length:1);flow=p.burn*.08;if(!RunwayArrival::pavement(airport,next)||infrastructure::blocked(next,2)) {reject(f,"Departure taxi route obstructed");break;}if(progress>=length-1e-7){nextLeg=true;v=0;}if(global::distance(old,next)>1e-8)heading=chart::bearing(old,next)*pi/180;
  }else if(phase==Phase::Roll){double cl=.45+1.35*std::clamp(f.speed/rotation,0.,1.);forces=runwayForces(f.route.type,f.fuel,ground,f.speed,.65,cl,1.,0.,false);v=std::max(0.,f.speed+forces.acceleration*dt);double move=(f.speed+v)*.5*dt;heading=direction>0?pi:0;next=advance(old,heading,move);next.alt=ground;rollDistance+=move;flow=p.burn*1.15;if(rollDistance>runwayAvailable||!RunwayArrival::onRunway(airport,next)){reject(f,"Take-off runway overrun");break;}lift=v>=rotation&&runwayForces(f.route.type,f.fuel,ground,v,.65,.45+1.35*std::clamp(v/rotation,0.,1.),1.,0.,false).lift>=(aeroSpec(f.route.type).emptyMass+f.fuel)*gravityAt(ground);
  }else{v=std::min(p.cruise,v+e.airAcceleration*dt);double goal=chart::bearing(old,f.route.destination)*pi/180;if(old.alt-ground>350)heading=wrap(heading+std::clamp(wrap(goal-heading),-.015*dt,.015*dt));next=advance(old,heading,(f.speed+v)*.5*dt);next.alt=std::min(p.altitude,old.alt+e.climb*dt);flow=p.burn*1.1;if(!clear(airport,next,ground)){reject(f,"Departure climb terrain or obstacle conflict");break;}done=next.alt>=p.altitude-1e-6&&std::abs(v-p.cruise)<.01;}
  if(f.fuel<flow*dt+f.reserveFuel()){reject(f,"Departure would consume protected reserve");break;}f.fuel-=flow*dt;f.elapsed+=dt;f.travelled+=global::distance(old,next);f.location=next;f.speed=v;f.heading=heading;
  if(nextLeg){if(++leg==count){phase=Phase::Roll;f.heading=direction>0?pi:0;rollDistance=0;}else segment(next,taxi[leg]);}
  if(lift)phase=Phase::Climb;if(done){phase=Phase::Complete;f.state=State::Cruise;}
 }}
 bool begin(Flight& f,Plan p){ // Verify both runway directions with the same controller used in flight.
  if(!p.valid||p.from<0||p.from>=airportCount||dispatchFuel(p)>profile(p.type).capacity){reason="Invalid plan or insufficient dispatch fuel capacity";phase=Phase::Rejected;return false;}
  int preferred=std::cos(chart::bearing(p.origin,p.destination)*pi/180)>=0?-1:1;
  for(int dir:{preferred,-preferred}){RunwayDeparture trial;Flight simulated;if(!trial.init(simulated,p,dir))continue;for(int i=0;i<160&&trial.active();++i)trial.step(simulated,30);if(trial.phase==Phase::Complete&&simulated.fuel>=p.requiredFuel-profile(p.type).burn*600){return init(f,p,dir);}}
  phase=Phase::Rejected;reason="No terrain- and fuel-checked departure direction";return false;
 }
};
}
