#pragma once
#include "RegionalWeather.hpp"
namespace eleeveon::engine::planet::weather {
// Local, deterministic rolling 12-hour surface estimate. Not a persisted snowpack
// or hydrological solver. Integrates water-equivalent snowfall and melt.
struct GroundCover {
 double waterMm=0,snowMm=0,iceMm=0;
 void step(const Snapshot& w,double hours){
  if(!std::isfinite(hours)||hours<=0)return;
  hours=std::min(hours,1.);
  const double rain=std::clamp(w.wetness,0.,1.)*8*hours;
  const double snow=std::clamp(w.snowPotential,0.,1.)*5*hours;
  snowMm=std::min(200.,snowMm+snow);
  const double melt=std::min(snowMm,std::max(0.,w.temperature-273.15)*.65*hours);
  snowMm-=melt;waterMm+=rain+melt;
  const double freeze=std::min(waterMm,std::max(0.,273.15-w.temperature)*.25*hours);
  waterMm-=freeze;iceMm+=freeze;
  const double thaw=std::min(iceMm,std::max(0.,w.temperature-273.15)*.45*hours);
  iceMm-=thaw;waterMm+=thaw;
  waterMm=std::clamp(waterMm-(.5+2*w.daylight)*hours,0.,12.);
  iceMm=std::clamp(iceMm,0.,30.);
 }
 double snowDepthM()const{return snowMm*.008;} // approximate fresh snow density 125 kg/m3
 double snowCover()const{return std::clamp(snowDepthM()/.12,0.,1.);}
 double traction()const{return std::clamp(1.-.30*waterMm/12.-.40*snowCover()-.52*std::clamp(iceMm/3.,0.,1.),.18,1.);}
};
inline GroundCover recentCover(Geo g,double epoch){GroundCover c;if(!geography(g).land)return c;for(int i=23;i>=0;--i)c.step(at(g,epoch-(i+.5)*1800),.5);return c;}
struct CoverCache {
 Geo where{};double epoch=0;bool ready=false;GroundCover cover{};
 const GroundCover& get(Geo g,double time){if(!ready||std::abs(time-epoch)>=300||global::distance(g,where)>100||std::abs(g.alt-where.alt)>20){where=g;epoch=time;cover=recentCover(g,time);ready=true;}return cover;}
};
inline double walkingHazardScale(const Snapshot& w,const GroundCover& c){return std::clamp(walkingScale(w)*(.65+.35*c.traction()),.40,1.);}
inline double roadTraction(bool rain,bool storm){return storm?.57:rain?.74:1.;}
inline const char* hazard(const Snapshot& w,const GroundCover& c){if(w.condition==Condition::Blizzard)return "BLIZZARD - poor visibility";if(w.condition==Condition::Storm)return "THUNDERSTORM - strong wind";if(c.iceMm>1)return "ICE - reduced traction";if(c.snowCover()>.35)return "SNOW - reduced traction";if(w.visibility<1500)return "LOW VISIBILITY";if(c.waterMm>3)return "WET SURFACE";return "No severe surface hazard";}
// Unit vector in local east/up/south frame, derived from the same seasonal epoch as weather::at.
inline Vec sunlight(Geo g,double epoch){return skyfield::sun(g,epoch);}
struct SkyTone {double r,g,b;};
struct SkyPalette {SkyTone zenith,horizon;};
inline SkyPalette palette(const Snapshot& w){
 double sun=w.solarAngle/deg,day=std::clamp((sun+7.)/20.,0.,1.),twilight=std::max(0.,1.-std::abs(sun-1.)/13.)*(1-.8*w.cloud);
 auto tone=[&](SkyTone night,SkyTone clear,SkyTone dusk,double haze){auto ch=[&](double n,double d,double t){return std::clamp(n+(d-n)*day+(t-d)*twilight*haze,0.,255.);};return SkyTone{ch(night.r,clear.r,dusk.r),ch(night.g,clear.g,dusk.g),ch(night.b,clear.b,dusk.b)};};
 double grey=w.cloud*day;auto z=tone({7,13,30},{62+65*grey,135-15*grey,203-50*grey},{137,86,138},.7);auto h=tone({17,25,44},{166-15*grey,203-25*grey,225-42*grey},{255,140,85},1.);return {z,h};
}
}
