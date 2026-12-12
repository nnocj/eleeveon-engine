#pragma once
#include "PlanetaryGeography.hpp"
namespace eleeveon::engine::planet {
// Deterministic global climate foundation, shared by future terrain chunks.
enum class SurfaceBiome { Ocean, TemperateLand, FrozenOcean, PolarDesert, Glacier, IceMountain, IceValley, Geothermal };
struct SurfaceClimate { double temperature, elevation; bool ice, land; SurfaceBiome biome; double iceThickness, crevasseDepth; };
inline SurfaceClimate surfaceClimate(Geo g){
 const auto a=geography(g);
 const double temperature=a.temperature,elevation=a.elevation,moisture=a.moisture;
 const bool land=a.land,ice=a.ice;
 const double cold=std::max(1.,272.-temperature);
 SurfaceBiome biome=land?SurfaceBiome::TemperateLand:SurfaceBiome::Ocean;
 if(ice) biome=!land?SurfaceBiome::FrozenOcean:elevation>2200?SurfaceBiome::IceMountain:moisture<.22?SurfaceBiome::PolarDesert:elevation<550?SurfaceBiome::IceValley:SurfaceBiome::Glacier;
 else if(land&&a.geothermal>8.) biome=SurfaceBiome::Geothermal;
 const double thickness=ice?(land?cold*(2.+12.*moisture):std::min(8.,cold*.22)):0.;
 const double crevasse=biome==SurfaceBiome::Glacier?std::min(thickness*.5,35.*std::pow(moisture,8.)):0.;
 return {temperature,elevation,ice,land,biome,thickness,crevasse};
}
inline double solarDeclination(Planet p,double orbitalPhase){return std::asin(std::sin(p.axialTilt)*std::sin(orbitalPhase));}
inline double solarElevation(Planet p,Geo g,double orbitalPhase,double hourAngle){double d=solarDeclination(p,orbitalPhase);return std::asin(std::clamp(std::sin(g.lat)*std::sin(d)+std::cos(g.lat)*std::cos(d)*std::cos(hourAngle),-1.,1.));}
}
