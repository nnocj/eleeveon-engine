#pragma once
#include "FlightAerodynamics.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Simplified longitudinal wheel/wing model, dry pavement, no wind. Flap and
// spoiler coefficients are provisional fictional airframe data.
struct RunwayForces {double lift=0,drag=0,thrust=0,normal=0,rolling=0,braking=0,acceleration=0;};
inline double flapCLmax(Class c,double flap){return aeroSpec(c).clMax+1.05*std::clamp(flap,0.,1.);}
inline double configuredStall(Class c,double mass,double altitude,double flap){auto s=aeroSpec(c);return std::sqrt(2*mass*gravityAt(altitude)/(std::max(.001,densityAt(altitude))*s.wingArea*flapCLmax(c,flap)));}
inline RunwayForces runwayForces(Class c,double fuel,double altitude,double speed,double flap,double cl,double throttle,double brake,bool spoilers){auto s=aeroSpec(c);double m=s.emptyMass+std::max(0.,fuel),g=gravityAt(altitude),rho=densityAt(altitude),q=.5*rho*speed*speed*s.wingArea;RunwayForces r;
 cl=std::clamp(cl,0.,flapCLmax(c,flap));if(spoilers)cl*=.22;
 r.lift=q*cl;r.drag=q*(s.cd0+s.induced*cl*cl+.025*flap+(spoilers?.065:0));r.thrust=availableThrust(s,rho,speed)*std::clamp(throttle,0.,1.);r.normal=std::max(0.,m*g-r.lift);r.rolling=.018*r.normal;r.braking=.34*std::clamp(brake,0.,1.)*r.normal;r.acceleration=(r.thrust-r.drag-r.rolling-r.braking)/m;return r;}
inline double rotationSpeed(Class c,double fuel,double altitude,double nominal){return std::max(nominal,1.12*configuredStall(c,aeroSpec(c).emptyMass+fuel,altitude,.65));}
inline double approachSpeed(Class c,double fuel,double altitude,double nominal){return std::max(nominal,1.20*configuredStall(c,aeroSpec(c).emptyMass+fuel,altitude,1.));}
// Guided longitudinal approach: force balance along a prescribed glide path.
// Lift is trimmed for path angle; the speed brake supplements aerodynamic drag.
struct ApproachForces {double acceleration=0,throttle=0,flap=0,lift=0,drag=0,thrust=0,stall=0;bool liftLimited=false;};
inline ApproachForces approachForces(Class c,double fuel,double altitude,double speed,double target,double slope,double remaining){auto s=aeroSpec(c);double mass=s.emptyMass+std::max(0.,fuel),g=gravityAt(altitude),rho=densityAt(altitude),v=std::max(1.,speed),q=.5*rho*v*v*s.wingArea,gamma=-std::atan(slope);ApproachForces r;
 r.flap=std::clamp(1.-remaining/35000.,0.,1.);r.stall=configuredStall(c,mass,altitude,r.flap);double cl=mass*g*std::cos(gamma)/std::max(1.,q);r.liftLimited=cl>flapCLmax(c,r.flap);cl=std::min(cl,flapCLmax(c,r.flap));r.lift=q*cl;r.drag=q*(s.cd0+s.induced*cl*cl+.025*r.flap);double maxT=availableThrust(s,rho,v),desired=std::clamp((target-v)*.5,-2.,2.);double required=r.drag+mass*(desired+g*std::sin(gamma));if(required<0){r.drag+=std::min(-required,q*.10);required=r.drag+mass*(desired+g*std::sin(gamma));}r.thrust=std::clamp(required,0.,maxT);r.throttle=r.thrust/std::max(1.,maxT);r.acceleration=(r.thrust-r.drag)/mass-g*std::sin(gamma);return r;}
inline double stoppingDistance(Class c,double fuel,double alt,double speed){double distance=0;for(int i=0;i<4800&&speed>1e-6;++i){auto r=runwayForces(c,fuel,alt,speed,1.,1.1,0.,1.,true);double v=std::max(0.,speed+r.acceleration*.25);distance+=(speed+v)*.125;speed=v;}return speed>1e-6?1e12:distance;}
// Hermite flare: preserve 3-degree approach height and slope at entry,
// smoothly reduce sink rate to a nonzero safe touchdown slope.
inline double flareHeight(double remaining,double flareDistance=280.){constexpr double slope=.052407779283;constexpr double contact=.009;if(remaining>=flareDistance)return remaining*slope;double u=std::clamp(remaining/flareDistance,0.,1.);return flareDistance*((-2*u*u*u+3*u*u)*slope+(u*u*u-2*u*u+u)*contact+(u*u*u-u*u)*slope);}
inline double flareSlope(double remaining,double flareDistance=280.){constexpr double slope=.052407779283;constexpr double contact=.009;if(remaining>=flareDistance)return slope;double u=std::clamp(remaining/flareDistance,0.,1.);return (-6*u*u+6*u)*slope+(3*u*u-4*u+1)*contact+(3*u*u-2*u)*slope;}
}
