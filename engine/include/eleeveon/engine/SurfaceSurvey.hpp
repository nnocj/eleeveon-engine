#pragma once
#include "CelestialScale.hpp"
#include "PlanetaryClimate.hpp"
#include <algorithm>
namespace eleeveon::engine::space {
struct SurfaceSurvey { bool solid=false; double gravity=0, pressure=0, temperature=0, elevation=0; };
// Approximate fictional surface conditions; pressure in Pa, temperature in K.
inline SurfaceSurvey surveySurface(int body,double lat,double lon){
 if(!validBody(body)||!std::isfinite(lat)||!std::isfinite(lon)||std::abs(lat)>1.570796326795||!celestial[body].solid)return {};
 constexpr double pressure[]={0,9200000,101325,610,0,0,0,0,1200,18000,0,10,0,0,0,0};
 constexpr double temperature[]={440,737,288,210,0,0,0,250,420,310,0,65,0,39,0,25};
 double relief=std::sin(17*std::sin(lat)+9*std::cos(lat)*std::cos(lon))*std::cos(13*std::cos(lat)*std::sin(lon));
 SurfaceSurvey s{true,celestial[body].gravity(),pressure[body],temperature[body]-25*std::abs(std::sin(lat)),relief*900};
 if(body==2){auto c=planet::surfaceClimate({lat,lon});s.temperature=c.temperature;s.elevation=c.elevation;}
 return s;
}
// The initial powered lander is limited to airless and low-pressure worlds.
inline bool poweredSurfaceSupported(int body){return validBody(body)&&body!=homeBody&&celestial[body].solid&&surveySurface(body,0,0).pressure<=20000.;}
inline bool suitSuitable(int suit,SurfaceSurvey s){
 if(!s.solid||suit<0||suit>=6)return false;
 constexpr double minT[]={270,250,230,210,20,180},maxT[]={310,320,340,340,310,480},maxP[]={110000,150000,150000,200000,200000,300000};
 return s.temperature>=minT[suit]&&s.temperature<=maxT[suit]&&s.pressure<=maxP[suit]&&(s.pressure>=60000||suit>=2);
}
}
