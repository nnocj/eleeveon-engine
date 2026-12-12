#pragma once
#include "PlanetaryFrame.hpp"
namespace eleeveon::engine::space {
// Game-scale recovery model; pressure and speed gates prevent unsafe deployment.
inline double recoveryDynamicPressure(double rho,double speed){return .5*std::max(0.,rho)*speed*speed;}
inline bool safeChute(double altitude,double rho,double speed,double radial){return altitude>=0&&altitude<3500&&speed<200&&radial<0&&recoveryDynamicPressure(rho,speed)<24000;}
inline bool safeDrogue(double a,double rho,double speed,double radial){return a>0&&a<12000&&speed<280&&radial<0&&recoveryDynamicPressure(rho,speed)<24000;}
inline bool safeMain(double a,double rho,double speed,double radial){return a>0&&a<4500&&speed<85&&radial<0&&recoveryDynamicPressure(rho,speed)<5000;}
inline double inflation(double age,double duration){double t=std::clamp(age/duration,0.,1.);return t*t*(3-2*t);}
inline double recoveryPlasma(double heat){return std::clamp((heat-3000.)/30000.,0.,1.);}
inline double recoveryTerminalSpeed(double mass,double gravity,double rho,double area){return std::sqrt(2*std::max(0.,mass)*gravity/std::max(1e-9,rho*area));}
}
namespace eleeveon::engine::space {
inline planet::Vec shuttleLift(planet::Vec up,planet::Vec air,double rho,double mass,double area,double ratio,double altitude,double gravity){
 double speed=planet::norm(air);if(speed<1||mass<=0)return {};
 auto direction=air*(1/speed);auto normal=up-direction*planet::dot(up,direction);double n=planet::norm(normal);if(n<1e-6)return {};
 double sink=std::clamp(altitude*.015,altitude<30?1.2:4.,100.);double radial=planet::dot(up,air);
 double demand=std::clamp(gravity+(-sink-radial)*.12,0.,2.5*gravity);
 double available=recoveryDynamicPressure(rho,speed)*area*ratio/mass;
 return normal*(std::min(demand/n,available)/n);
}
}
namespace eleeveon::engine::space {
inline double shuttleDragFactor(double speed){return .32+.68*std::clamp((speed-140.)/160.,0.,1.);}
inline planet::Vec shuttleGuidedLift(planet::Vec up,planet::Vec air,double rho,double mass,double area,double ratio,double altitude,double gravity,double radius,double sink,planet::Vec steer){
 using namespace planet;double speed=norm(air);if(speed<1||mass<=0)return {};auto along=air*(1/speed);auto normal=up-along*dot(up,along);double n=norm(normal);if(n<1e-6)return {};double radial=dot(up,air);double tangent2=std::max(0.,speed*speed-radial*radial);double required=std::max(0.,gravity-tangent2/(radius+altitude));double demand=std::clamp(required+(-sink-radial)*(altitude<200?.65:.22),0.,2.5*gravity);auto vertical=normal*(demand/(n*n));auto lateral=steer-along*dot(steer,along);double cap=recoveryDynamicPressure(rho,speed)*area*ratio/mass;auto result=vertical+lateral;double mag=norm(result);return mag>cap&&mag>0?result*(cap/mag):result;
}
}
