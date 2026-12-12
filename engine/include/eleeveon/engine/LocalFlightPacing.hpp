#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
// Preserve near-surface timing; accelerate only the high-altitude portions.
inline double localFlightRate(double altitude,double base){double t=std::clamp((altitude-80.)/700.,0.,1.);return base*(1.+.4*t*t*(3.-2.*t));}
template<class Step> inline double advanceLocalFlight(double dt,double rate,Step step){double remaining=std::clamp(dt,0.,.05)*rate, advanced=0;while(remaining>1e-9){double h=std::min(.05,remaining);if(!step(h))break;remaining-=h;advanced+=h;}return advanced;}
}
