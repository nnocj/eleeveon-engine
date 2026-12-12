#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
inline double ascentSmooth(double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
// Presentation distance in planet radii; never changes physical position.
inline double ascentGlobeDistance(double altitude,double radius,double zoom){
 if(radius<=0)return 1.05;
 double reveal=ascentSmooth((altitude-10000.)/190000.);
 double near=1.025+std::max(0.,altitude)/radius;
 return std::max(1.025,(near+1.65*reveal)*std::max(1.,zoom));
}
inline double ascentCraftPullback(double altitude){return 1.+1.5*ascentSmooth((altitude-1200.)/198800.);}
}
