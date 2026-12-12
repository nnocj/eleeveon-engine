#pragma once
#include "eleeveon/engine/WeatherHazards.hpp"
#include "eleeveon/graphics/Draw.hpp"
namespace eleeveon::worlds::native {
namespace wx=engine::planet::weather;
enum class LightMode {Automatic,Day,Night};
struct EnvironmentPresentation {wx::Snapshot weather;graphics::Color sky;double illumination,fog;};
inline EnvironmentPresentation environmentPresentation(engine::planet::Geo where,double epoch,LightMode mode=LightMode::Automatic){
 auto w=wx::at(where,epoch);if(mode!=LightMode::Automatic){w.daylight=mode==LightMode::Day?1:0;w.solarAngle=mode==LightMode::Day?.8:-.8;}
 auto z=wx::palette(w).zenith;auto byte=[](double x){return static_cast<unsigned char>(std::clamp(x,0.,255.));};
 return {w,{byte(z.r),byte(z.g),byte(z.b),255},.26+.74*w.daylight*(1-.27*w.cloud),std::clamp((1-w.visibility/45000.)*.28,0.,.28)};
}
inline void applyEnvironment(graphics::DrawList& list,int width,int height,const EnvironmentPresentation& e,double t){
 if(width<=0||height<=0)return;list.environmentTint(e.illumination,e.sky,e.fog);graphics::DrawList particles;auto m=graphics::screenProjection(width,height);
 if(e.weather.precipitation>.08){int count=int(140*e.weather.precipitation);bool snow=e.weather.temperature<273.15;double drift=std::clamp(e.weather.windEast,-20.,20.)*3;
 for(int i=0;i<count;i++){auto wrap=[](double a,double size){auto r=std::fmod(a,size);return r<0?r+size:r;};double x=wrap(i*97.31+t*drift,width),y=wrap(i*71.93+t*(snow?36:390),height);if(snow)particles.rectangle(x,y,2,2,{225,234,242,140},m);else particles.line({x,y,0},{x+drift*.05,y+10,0},{181,209,230,100},m,false);}}
 list.insertWorldOverlay(particles);
}
struct EnvironmentGains {double ambient,wind,rain,engine;};
inline EnvironmentGains environmentGains(const wx::Snapshot& w,double enginePower,bool airborne,bool space){if(space)return {0,0,0,std::clamp(enginePower,0.,1.)*.13};return {.075,.025+.075*std::clamp(std::hypot(w.windEast,w.windNorth)/24.,0.,1.)+(airborne?.035:0),.13*w.wetness,.15*std::clamp(enginePower,0.,1.)};}
}
