#pragma once
#include "PlanetaryFrame.hpp"
#include "SpaceVehicles.hpp"
#include "FacilityLayout.hpp"
#include "RecoveryPhysics.hpp"
namespace eleeveon::engine::space {
// A bounded, numerical entry prediction. All positions and velocities are SI inertial.
struct DeorbitPlan { bool valid=false; double wait=0, burn=0, fuel=0, entryTime=0, miss=0; planet::Vec entry{}; };
inline planet::Vec corotatingVelocity(planet::Planet b,planet::Vec p){return planet::rotatingAirVelocity(b,p);}
inline double osculatingPeriapsis(planet::Planet b,planet::Vec p,planet::Vec v){using namespace planet;double r=norm(p),mu=b.mu();if(r<1)return -b.radius;double h2=std::max(0.,dot(p,p)*dot(v,v)-dot(p,v)*dot(p,v));double e=dot(v,v)*.5-mu/r;return h2/(mu*(1+std::sqrt(std::max(0.,1+2*e*h2/(mu*mu)))))-b.radius;}
inline void orbitCoast(planet::Planet b,planet::Vec& p,planet::Vec& v,double dt){auto a=planet::gravity(b,p);p=p+v*dt+a*(.5*dt*dt);v=v+(a+planet::gravity(b,p))*(.5*dt);}
inline double deorbitDeltaV(planet::Planet b,planet::Vec p,planet::Vec v,double peri){using namespace planet;if(osculatingPeriapsis(b,p,v)<=peri)return 0;double lo=0,hi=norm(v)*.9;for(int i=0;i<36;++i){double m=(lo+hi)*.5;if(osculatingPeriapsis(b,p,v*(1-m/norm(v)))>peri)lo=m;else hi=m;}return hi;}
// Predict burn, ballistic coast and hypersonic deceleration to the terminal-energy gate.
inline DeorbitPlan predictEntry(planet::Planet b,planet::Vec p,planet::Vec v,double t,double mass,double prop,double flow,double exhaust,double peri=-15000,double area=45,double ratio=4.5){using namespace planet;DeorbitPlan out; if(mass<=0||prop<=0||flow<=0||exhaust<=0)return out;double used=0,elapsed=0;bool burning=true;for(int i=0;i<50000;++i){double h=norm(p)-b.radius;auto air=v-corotatingVelocity(b,p);double speed=norm(air);if(!burning&&h<30000&&speed<300){out.valid=true;out.entry=rotateToInertial(b,p,t+elapsed);out.entryTime=elapsed;out.burn=used/flow;out.fuel=used;return out;}if(burning&&osculatingPeriapsis(b,p,v)<=peri+.1)burning=false;double dt=burning?.02:h>130000?1.:(ratio>0?.05:.02);if(burning){double dvNeed=deorbitDeltaV(b,p,v,peri);double take=std::min({flow*dt,prop-used,burnFuel(mass-used,dvNeed,exhaust)});if(take<=1e-8){burning=false;continue;}double dv=ratio>0?exhaust*std::log((mass-used)/(mass-used-take)):exhaust*take/(mass-used);v=v-v*(dv/norm(v));used+=take;}if(h>130000){orbitCoast(b,p,v,dt);}else{auto up=p*(1/norm(p));double rho=density(b,h);auto drag=air*(-.5*rho*speed*(burning?3.:area)/(mass-used));auto lift=burning?Vec{}:shuttleGuidedLift(up,air,rho,mass-used,area,ratio,h,b.surfaceGravity,b.radius,100.,{});v=v+(gravity(b,p)+drag+lift)*dt;p=p+v*dt;}elapsed+=dt;if(h<0||norm(p)>b.radius+20000000||!std::isfinite(norm(p)))return out;}return out;}
inline DeorbitPlan planDeorbit(planet::Planet b,planet::Vec p,planet::Vec v,double time,double mass,double prop,double flow,double exhaust,double area=45,double ratio=4.5,double targetX=aerospaceRunwayX,double targetZ=aerospaceTouchdownZ,double downrange=18000.,double maxMiss=30000.){using namespace planet;DeorbitPlan best;best.miss=1e30;double r=norm(p);if(r<=b.radius+100000||mass<=prop||prop<=0)return best;double energy=dot(v,v)*.5-b.mu()/r;if(energy>=0)return best;double a=-b.mu()/(2*energy),period=2*pi*std::sqrt(a*a*a/b.mu());if(period>18000||period<100)return best;
 // The prediction terminates below 30 km at <300 m/s; reserve local crossrange for approach.
 auto target=position(b,atlasToGeo(b,targetX,targetZ));
 auto score=[&](Vec q,Vec u,double wait){auto c=predictEntry(b,q,u,time+wait,mass,prop,flow,exhaust,-15000,area,ratio);if(!c.valid)return;auto g=geographic(b,c.entry);auto t=geographic(b,target);double direction=dot(u,Vec{-q.z,0,q.x})>=0?1.:-1.;auto aim=position(b,{t.lat,t.lon-direction*downrange/b.radius,0});double angle=std::acos(std::clamp(dot(c.entry,aim)/(norm(c.entry)*norm(aim)),-1.,1.));c.miss=angle*b.radius;c.wait=wait;if(c.miss<best.miss)best=c;};
 Vec q=p,u=v;double coarse=period/48;double horizon=period;for(int i=0;i<=48;++i){score(q,u,i*coarse);if(i<48)for(int j=0;j<24;++j)orbitCoast(b,q,u,coarse/24);}
 auto refine=[&](){if(!best.valid)return;double center=best.wait;for(int k=0;k<(ratio>0?5:7);++k){double span=coarse/std::pow(6.,k);for(int j=-6;j<=6;++j){double w=center+j*span/6;if(w<0||w>horizon)continue;Vec q=p,u=v;int steps=std::max(1,int(std::ceil(w/(ratio>0?5.:.25))));for(int i=0;i<steps;++i)orbitCoast(b,q,u,w/steps);score(q,u,w);}center=best.wait;}};
 refine();
 // Planet rotation leaves a small ground-track gap in a single revolution.
 if(!best.valid||best.miss>maxMiss){horizon=2*period;for(int i=49;i<=96;++i){for(int j=0;j<24;++j)orbitCoast(b,q,u,coarse/24);score(q,u,i*coarse);}refine();}
 // Refuse high-inclination / unreachable entry corridors rather than burning blindly.
 if(best.miss>maxMiss)best.valid=false;return best;
}
}
