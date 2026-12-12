#pragma once
#include "PlanetaryFrame.hpp"
#include "SpaceVehicles.hpp"
namespace eleeveon::engine::space {
struct StageRecovery {
 enum State { Attached, Coast, Braking, Landed, Failed, Captured, Boostback, EntryBurn } state=Attached;
 planet::Vec p{},v{};
 double fuel=0,capacity=0,dry=0,flow=0,exhaust=0,consumption=0;
 bool tower=false;
 planet::Vec site{};
 double elapsed=0, arms=0;
 bool boostbackDone=false, entryDone=false;
 bool active() const {return state==Coast||state==Braking||state==Boostback||state==EntryBurn;}
 planet::Vec currentSite(planet::Planet body) const {
  using namespace planet;
  if(norm(site)==0 || body.rotationPeriod<=0)return site;
  const double a=elapsed*2*pi/body.rotationPeriod;
  return {site.x*std::cos(a)-site.z*std::sin(a),site.y,site.x*std::sin(a)+site.z*std::cos(a)};
 }
 void step(planet::Planet body,double dt){
  using namespace planet;
  if(dt<=0)return;
  if(state==Landed||state==Captured){p=rotateToInertial(body,p,-dt);v={-p.z*2*pi/body.rotationPeriod,0,p.x*2*pi/body.rotationPeriod};elapsed+=dt;return;}
  if(!active())return;
  const double r=norm(p); if(r<=0){state=Failed;return;}
  const Vec up=p*(1/r), air={-p.z*2*pi/body.rotationPeriod,0,p.x*2*pi/body.rotationPeriod};
  const Vec relative=v-air; const double h=r-body.radius, vertical=dot(relative,up);
  const double mass=dry+fuel; if(mass<=0||exhaust<=0){state=Failed;return;}
  Vec target=currentSite(body);
  const double deck=(norm(site)>0?std::max(0.,norm(site)-body.radius):0.)+(tower?25.:0.);
  const double clearance=h-deck;
  Vec error=target-p; error=error-up*dot(error,up);
  const double offset=norm(error); const Vec drag=relative*(-.5*density(body,h)*norm(relative)*12/mass);
  Vec thrust{}; consumption=0;
  const double maxAccel=flow*exhaust/mass;
  const double stopping=vertical*vertical/(2*std::max(.1,maxAccel-body.surfaceGravity));
  if(vertical<0 && clearance<stopping*1.65+450)state=Braking;
  const Vec horizontal=relative-up*vertical;
  if(state!=Braking && norm(site)>0 && !boostbackDone && h>15000 && fuel>dry*.14){
   state=Boostback;
   const double tof=std::max(20.,(vertical+std::sqrt(std::max(0.,vertical*vertical+2*body.surfaceGravity*std::max(0.,clearance))))/body.surfaceGravity);
   const Vec desired=error*std::min(1./std::max(20.,tof-3.),650./std::max(1.,offset));
   const Vec delta=desired-horizontal;
   if(norm(delta)<5 || elapsed>100 || fuel<=dry*.15){boostbackDone=true;state=Coast;}
   else {consumption=std::min({flow*.85,std::max(0.,fuel-dry*.14)/dt,norm(delta)*mass/(exhaust*dt)});thrust=delta*(consumption*exhaust/(mass*norm(delta)));}
  }
  if(state!=Braking && state!=Boostback && !entryDone && vertical<0 && h<45000 && h>5000 && norm(relative)>350 && fuel>dry*.32){
   state=EntryBurn;consumption=std::min(flow*.45,std::max(0.,fuel-dry*.32)/dt);thrust=relative*(-consumption*exhaust/(mass*norm(relative)));
  } else if(state==EntryBurn){entryDone=true;state=Coast;}
  if(state!=Braking)fuel=std::max(0.,fuel-consumption*dt);
  if(state==Braking){
   double desired=-std::min(100.,std::max(.8,std::min(std::sqrt(std::max(0.,clearance)*4.),clearance*.12+.8)));
   if(norm(site)>0&&clearance<35.&&(offset>(tower?1.0:4.)||norm(horizontal)>2.))desired=std::clamp((8.-clearance)*.45,-5.,3.);
   Vec desiredHorizontal=norm(site)>0?error*std::min(.12,35./std::max(1.,offset)):Vec{};
   Vec demand=up*(body.surfaceGravity+(desired-vertical)*.8)+(desiredHorizontal-(relative-up*vertical))*.6;
   const double magnitude=norm(demand);
   consumption=std::min({flow,fuel/dt,magnitude*mass/exhaust});
   if(magnitude>0)thrust=demand*(consumption*exhaust/(mass*magnitude));
   fuel=std::max(0.,fuel-consumption*dt);
  }
  v=v+(gravity(body,p)+drag+thrust)*dt;p=p+v*dt;elapsed+=dt;
  const Vec postUp=p*(1/norm(p)),postAir={-p.z*2*pi/body.rotationPeriod,0,p.x*2*pi/body.rotationPeriod};
  const Vec postRelative=v-postAir;const double postClearance=norm(p)-body.radius-deck;
  const Vec postTarget=currentSite(body);const Vec postError=postTarget-p;const double postOffset=norm(postError-postUp*dot(postError,postUp));
  if(tower&&postOffset<3&&postClearance<12&&postClearance>=0&&norm(postRelative)<5)arms=std::min(1.,arms+dt*2);else arms=std::max(0.,arms-dt*2);
  if(postClearance<=0){
   const bool safe=tower?postOffset<2&&norm(postRelative)<=3&&arms>=.95:norm(postRelative)<=3&&(norm(site)==0||postOffset<8);
   state=safe?(tower?Captured:Landed):Failed;
   p=p*((body.radius+deck)/std::max(1.,norm(p)));if(safe)v={-p.z*2*pi/body.rotationPeriod,0,p.x*2*pi/body.rotationPeriod};consumption=0;
  }
 }
};
}
