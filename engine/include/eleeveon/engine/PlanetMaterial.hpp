#pragma once
#include <algorithm>
#include "CelestialScale.hpp"
#include "PlanetaryGeography.hpp"
#include <cmath>
namespace eleeveon::engine::space {
struct PlanetRGB { double r,g,b; };
inline PlanetRGB planetMaterial(int body,double lat,double lon,double light){
 double noise=std::sin(lon*5+std::sin(lat*7)*2)+.45*std::cos(lon*13-lat*9);
 PlanetRGB c{125,119,111};
 if(body==2){
 auto rgb=planet::geographyColour(planet::geography({lat,lon,0}));c={rgb.r,rgb.g,rgb.b};
 }
 else if(validBody(body)&&!celestial[body].solid){double band=.5+.5*std::sin(lat*28+noise*.3);c=body==6?PlanetRGB{65+30*band,120+45*band,180+40*band}:PlanetRGB{155+65*band,105+65*band,65+65*band};}
 else if(body>=8){double v=18*noise;c=body<10?PlanetRGB{170+v,123+v,89+v}:PlanetRGB{145+v,170+v,190+v};}
 else {double v=18*noise;c=body==3?PlanetRGB{155+v,79+v,48+v}:PlanetRGB{125+v,119+v,111+v};}
 double k=.12+.88*std::clamp(light,0.,1.);return {c.r*k,c.g*k,c.b*k};
}
}
