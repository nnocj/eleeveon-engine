#pragma once
#include "PlanetaryHorizon.hpp"
namespace eleeveon::engine::planet {
struct Observer { double altitude, air, sky, horizonMeters, dip; };
inline Observer observer(Planet p,double altitude){double h=std::max(0.,altitude);double air=atmosphereBlend(p,h);return {h,air,std::sqrt(air),horizon(p,h),std::acos(p.radius/(p.radius+h))};}
inline double cloudVisibility(double eyeAltitude,double cloudAltitude){return 1.-std::clamp((eyeAltitude-cloudAltitude-100.)/600.,0.,1.);}
inline double localSolarMinute(double minute,Geo g){double m=std::fmod(minute+g.lon*720/pi,1440.);return m<0?m+1440:m;}
}
