#pragma once
#include "PlanetaryFrame.hpp"
namespace eleeveon::engine::planet {
// Stable spherical sagitta in the atlas-centred tangent chart.
inline double surfaceDrop(Planet p,double distance){double a=distance/p.radius;double s=std::sin(a*.5);return -2*p.radius*s*s;}
inline double atmosphereBlend(Planet p,double altitude){return std::clamp(density(p,altitude)/density(p,0),0.,1.);}
// Preserve the flat local gameplay patch; smoothly introduce curvature outside it.
inline double oceanExtensionHeight(Planet p,double x,double z,double inner=2250,double transition=1500){double e=x-2000,s=z-2000;double edge=std::max(std::abs(e),std::abs(s));double t=std::clamp((edge-inner)/transition,0.,1.);t=t*t*(3-2*t);return -1+surfaceDrop(p,std::hypot(e,s))*t;}
}
