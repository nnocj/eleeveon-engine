#pragma once
#include "PlanetaryFrame.hpp"
namespace eleeveon::engine::space {
// Candidate recovery field east of the existing aerospace entrance.
inline constexpr double capsuleSiteX=3200., capsuleSiteZ=1600.;
struct CapsuleGuidance { double range; planet::Vec acceleration; };
inline CapsuleGuidance capsuleGuidance(planet::Planet body,planet::Vec p,planet::Vec air,double time,double inflationFraction,double targetX=capsuleSiteX,double targetZ=capsuleSiteZ){
 using namespace planet;
 auto fixed=rotateToInertial(body,p,time); auto g=geographic(body,fixed); auto f=frame(body,g);
 auto target=position(body,atlasToGeo(body,targetX,targetZ));
 auto delta=target-fixed; double e=dot(delta,f.east),s=dot(delta,f.south),range=std::hypot(e,s);
 auto av=rotateToInertial(body,air,time); double limit=std::clamp(inflationFraction,0.,1.);
 double gain=std::min(.12,3.5/std::max(1.,range));
 auto steer=f.east*((e*gain-dot(av,f.east))*2.8)+f.south*((s*gain-dot(av,f.south))*2.8);
 double mag=norm(steer); if(mag>4.0*limit&&mag>0)steer=steer*(4.0*limit/mag);
 return {range,rotateToInertial(body,steer,-time)};
}
// Bank-limited aerodynamic steering before parachute deployment. Authority
// fades with dynamic pressure and never adds energy along the airflow.
inline planet::Vec capsuleEntrySteering(planet::Planet body,planet::Vec p,planet::Vec air,double time,double mass,double area,double targetX=capsuleSiteX,double targetZ=capsuleSiteZ){
 using namespace planet;
 double speed=norm(air), altitude=norm(p)-body.radius;
 if(speed<30 || mass<=0 || area<=0 || altitude>120000 || altitude<0) return {};
 auto fixed=rotateToInertial(body,p,time);
 auto target=position(body,atlasToGeo(body,targetX,targetZ));
 auto up=fixed*(1/norm(fixed));
 auto tangent=target-up*dot(target,up);
 double range=norm(tangent);
 if(range<1) return {};
 auto desired=rotateToInertial(body,tangent*(1/range),-time);
 auto along=air*(1/speed);
 auto lateral=desired-along*dot(desired,along);
 double authority=std::min(3.,.5*density(body,altitude)*speed*speed*area/mass*.25);
 return lateral*(authority*std::clamp(range/1000.,0.,1.));
}

}
