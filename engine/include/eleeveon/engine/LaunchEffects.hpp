#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct LaunchEffects { double thrust, expansion, flameLength, smoke, dust; int particles; };
inline LaunchEffects launchEffects(double throttle,double fuel,double flow,double exhaust,double densityRatio,double altitude,int budget){
 const double power= fuel>0 ? std::clamp(throttle,0.,1.) : 0.;
 const double air=std::clamp(densityRatio,0.,1.);
 return {power*flow*exhaust,1.+2.5*(1.-air),power*(1.5+2.*(1.-air)),power*air,power*air*std::clamp(1.-altitude/80.,0.,1.),int(power*std::clamp(budget,0,48))};
}
}
