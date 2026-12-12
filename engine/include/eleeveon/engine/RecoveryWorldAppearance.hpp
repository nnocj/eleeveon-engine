#pragma once
#include "RecoveryTerrain.hpp"
#include "PlanetMaterial.hpp"
#include "labadi/Climate.hpp"
namespace eleeveon::engine::space {
// All local land colours come from the same atlas height function used by recovery physics.
inline PlanetRGB zevotuSurfaceColour(double x,double z){
 auto geo=planet::atlasToGeo(planet::Planet{},x,z);auto rgb=planet::geographyColour(planet::geography(geo));return {rgb.r,rgb.g,rgb.b};
}
inline planet::Vec zevotuSun(int minute){double angle=(720.-minute)*planet::pi/720.;return {std::cos(angle),0,std::sin(angle)};}
inline double zevotuSurfaceLight(planet::Vec fixedNormal,int minute){return .14+.86*std::max(0.,planet::dot(fixedNormal,zevotuSun(minute)));}
inline PlanetRGB zevotuSkyColour(double altitude,int day,int minute){auto climate=labadi::climateAt(day,minute);double t=std::clamp(1.-altitude/85000.,0.,1.);t=t*t*(3-2*t);double daylight=climate.daylight;PlanetRGB c{15+145*daylight,24+176*daylight,49+175*daylight};if(climate.phase==labadi::DayPhase::Dawn||climate.phase==labadi::DayPhase::Dusk)c={194,126,105};if(climate.weather==labadi::Weather::Cloudy||climate.weather==labadi::Weather::Rain||climate.weather==labadi::Weather::Storm)c={145*(.24+.76*daylight),157*(.24+.76*daylight),174*(.24+.76*daylight)};return {5+(c.r-5)*t,9+(c.g-9)*t,22+(c.b-22)*t};}
}
