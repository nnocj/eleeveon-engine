#pragma once
#include "PlanetaryClimate.hpp"
#include "GlobalPlanetSpec.hpp"
#include "CelestialSky.hpp"
namespace eleeveon::engine::planet::weather {
enum class Condition {Clear,Cloudy,Rain,Snow,Storm,Blizzard,Fog};
enum class Biome {Ocean,Polar,Tundra,Alpine,Arid,Temperate,Woodland,Humid,Geothermal};
inline const char* name(Condition c){switch(c){case Condition::Cloudy:return "Cloudy";case Condition::Rain:return "Rain";case Condition::Snow:return "Snow";case Condition::Storm:return "Thunderstorm";case Condition::Blizzard:return "Blizzard";case Condition::Fog:return "Fog";default:return "Clear";}}
inline const char* name(Biome b){switch(b){case Biome::Ocean:return "Ocean";case Biome::Polar:return "Polar ice";case Biome::Tundra:return "Tundra";case Biome::Alpine:return "Alpine";case Biome::Arid:return "Arid";case Biome::Woodland:return "Woodland";case Biome::Humid:return "Humid";case Biome::Geothermal:return "Geothermal";default:return "Temperate";}}
struct Snapshot {double temperature,solarAngle,daylight,cloud,precipitation,windEast,windNorth,visibility,localHour,yearDay,wetness,snowPotential;Condition condition;Biome biome;};
// Continuous, bounded illustrative weather field, not a fluid/weather forecast solver.
// Seasonal epoch starts at northern spring equinox; longitude zero at midnight.
inline Snapshot at(Geo g,double epoch){
 const Planet p{};const auto a=geography(g);const auto u=global::unit(g);
 const double year=global::yearSeconds(),yearFraction=std::remainder(epoch,year)/year;
 const double season=skyfield::season(epoch);
 const double clock=std::remainder(epoch,p.rotationPeriod)*2*pi/p.rotationPeriod+g.lon;
 const double solar=solarElevation(p,g,season,clock-pi);
 const double daylight=std::clamp((solar+.105)/.30,0.,1.);
 const double seasonal=std::sin(season-.42)*std::sin(g.lat)*(a.land?15.:6.);
 const double diurnal=std::sin(clock-pi*.65)*(a.land?4.:1.5)*std::cos(g.lat);
 const double t=std::remainder(epoch,86400.*60)/(86400.);
 const double front=.50+.24*std::sin(13*u.x+8*u.z+2*pi*t/5.)+.18*std::cos(19*u.y-6*u.z-2*pi*t/12.);
 const double cloud=std::clamp(front*.78+a.moisture*.33-.10,0.,1.);
 const double temp=a.temperature+seasonal+diurnal-(g.alt-a.elevation)*.0065-2*cloud;
 const double precip=std::clamp((cloud-.57)*2.2,0.,1.)*std::clamp((7000.-(g.alt-a.elevation))/2500.,0.,1.);
 const double wind=3+12*front+12*precip;
 const auto f=frame(p,g);const Vec flow{std::cos(t*2*pi/12),.18,std::sin(t*2*pi/12)};
 const double east=wind*dot(flow,f.east),north=-wind*dot(flow,f.south);
 const double fog=std::clamp((a.moisture-.65)*2+(1-daylight)*.3-cloud*.3,0.,1.);
 const double visibility=std::clamp(45000.*std::exp(-4*precip-4*fog),350.,45000.);
 Condition c=Condition::Clear;
 if(precip>.08)c=temp<273.15?(precip>.60?Condition::Blizzard:Condition::Snow):(precip>.60?Condition::Storm:Condition::Rain);
 else if(fog>.60)c=Condition::Fog;else if(cloud>.42)c=Condition::Cloudy;
 Biome b=!a.land?Biome::Ocean:Biome::Temperate;
 if(a.ice)b=Biome::Polar;else if(a.land){if(a.geothermal>8)b=Biome::Geothermal;else if(a.elevation>2200)b=Biome::Alpine;else if(a.temperature<267)b=Biome::Tundra;else if(a.moisture<.25)b=Biome::Arid;else if(a.moisture>.72&&a.temperature>283)b=Biome::Humid;else if(a.moisture>.5)b=Biome::Woodland;}
 double hour=std::fmod(clock*12/pi+24.,24.);if(hour<0)hour+=24;
 return {std::clamp(temp,180.,340.),solar,daylight,cloud,precip,east,north,visibility,hour,(yearFraction<0?yearFraction+1:yearFraction)*year/86400.,temp>=273.15?precip:0.,temp<273.15?precip:0.,c,b};
}
// Bounded empirical coupling, with no claim of fluid dynamics or weather certification.
inline double seaWaveScale(const Snapshot& w){return 1.+std::clamp(std::hypot(w.windEast,w.windNorth)/24.,0.,1.)*.65+w.precipitation*.35;}
inline double walkingScale(const Snapshot& w){return std::clamp(1.-.18*w.wetness-.32*w.snowPotential,.65,1.);}
inline double windCrab(double bearing,double airspeed,const Snapshot& w){
 const double cross=w.windEast*std::cos(bearing)-w.windNorth*std::sin(bearing);
 return std::asin(std::clamp(-cross/std::max(1.,airspeed),-.65,.65));
}
}
