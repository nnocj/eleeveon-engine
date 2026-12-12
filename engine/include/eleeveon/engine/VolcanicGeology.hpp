#pragma once
#include "GlobalPlanetSpec.hpp"
#include <array>
namespace eleeveon::engine::planet::geology {
// Fictional fixed sites. All dimensions are SI; epochs are simulation seconds.
struct Volcano {const char* name;const char* lookoutName;Geo vent;double radius,relief,crater,cycleDays,offsetHours;};
inline constexpr double rad=pi/180.;
inline constexpr std::array<Volcano,2> volcanoes{{
 {"Theryn Mount Varo","Mount Varo Research Lookout",{-29.1*rad,171.7*rad,0},6500,1400,620,12,0},
 {"Theryn Mount Kera","Mount Kera Research Lookout",{-32.2*rad,166.5*rad,0},4800,850,480,19,36}
}};
inline double smooth(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
inline double distance(const Volcano& v,Geo g){return global::distance(v.vent,g);}
inline Geo offset(Geo g,double east,double north){auto f=frame(Planet{}, {g.lat,g.lon,0});auto p=f.origin+f.east*east-f.south*north;return geographic(Planet{},p*(Planet{}.radius/norm(p)));}
inline Geo lookout(const Volcano& v){return offset(v.vent,0,-v.radius*.94);}
// Conical relief with a broad smooth crater floor. Zero slope at outer edge.
inline double relief(const Volcano& v,double d){if(d>=v.radius)return 0;double cone=v.relief*(1-smooth(d/v.radius));return cone-v.relief*.32*(1-smooth(d/v.crater));}
enum class Phase {Dormant,Unrest,Erupting,Cooling};
inline const char* name(Phase p){switch(p){case Phase::Unrest:return "VOLCANIC UNREST";case Phase::Erupting:return "ERUPTION - exclusion zone";case Phase::Cooling:return "COOLING - hot rock";default:return "Dormant";}}
struct Activity {Phase phase=Phase::Dormant;double intensity=0,hotRadius=0,tremor=0,plumeHeight=0;};
inline Activity activity(const Volcano& v,double epoch){if(!std::isfinite(epoch))return {};double cycle=v.cycleDays*86400.;double h=std::fmod(epoch+v.offsetHours*3600,cycle);if(h<0)h+=cycle;h/=3600.;if(h<3)return {Phase::Unrest,.15+.25*smooth(h/3),0,.15,0};if(h<9){double strength=.35+.65*std::sin(pi*(h-3)/6);return {Phase::Erupting,strength,600+1200*strength,.3+.7*strength,1200+3000*strength};}if(h<24){double cool=1-smooth((h-9)/15);return {Phase::Cooling,.3*cool,800*cool,.1*cool,0};}return {};}
struct Hazard {const Volcano* site=nullptr;Activity activity{};double range=0,ash=0;bool hot=false;};
inline Hazard hazard(Geo g,double epoch,double windEast=0,double windNorth=0){Hazard out;double best=1e20;for(const auto& v:volcanoes){if(std::abs(g.lat-v.vent.lat)>.02)continue;double d=distance(v,g);if(d>45000||d>=best)continue;best=d;auto a=activity(v,epoch);auto f=frame(Planet{},v.vent);auto q=f.local(position(Planet{}, {g.lat,g.lon,0}));double speed=std::hypot(windEast,windNorth),ash=0;if(a.phase==Phase::Erupting){double along=speed>.1?(q.x*windEast-q.z*windNorth)/speed:0;double across=speed>.1?std::abs(q.x*windNorth+q.z*windEast)/speed:d;double reach=12000+std::min(speed,25.)*900.;double width=1800+.18*std::max(0.,along);if(along>=-2000&&along<reach&&g.alt<6000+v.relief)ash=a.intensity*(1-smooth(std::max(0.,along)/reach))*(1-smooth(across/width));}out={&v,a,d,std::clamp(ash,0.,1.),a.hotRadius>0&&d<a.hotRadius};}return out;}
inline bool blocksEntry(Geo from,Geo to,double epoch){auto h=hazard(to,epoch);return h.hot&&distance(*h.site,from)>h.range;}
}
