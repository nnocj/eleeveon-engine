#pragma once
#include "PlanetaryGeography.hpp"
#include <array>
namespace eleeveon::engine::planet::nature {
// Bounded, deterministic regional features. All locations use the shared globe.
enum class Kind {Forest,Glacier,Spring,Geyser,Mine,Farm};
struct Site {const char* name;const char* category;Kind kind;Geo centre;int continent;double radius;};
inline constexpr std::array<Site,6> sites{{
 {"Norlith Cedar Forest","Forest woodland",Kind::Forest,{32*deg,-65*deg,0},2,900},
 {"Iskarya Blue Ice Glacier","Glacier polar ice",Kind::Glacier,{-74*deg,25*deg,0},6,1800},
 {"Theryn Varo Hot Springs","Geothermal hot spring",Kind::Spring,{-29.1*deg,171.64*deg,0},5,100},
 {"Theryn Kera Geyser Field","Geothermal geyser",Kind::Geyser,{-32.2*deg,166.45*deg,0},5,110},
 {"Velora Iron Ridge","Mineral deposit iron ore",Kind::Mine,{17*deg,118*deg,0},3,350},
 {"Sorevia Coastal Grain Farm","Agriculture farm crops",Kind::Farm,{-16*deg,-83*deg,0},4,300}
}};
inline Geo surface(Geo g){g.alt=geography(g).elevation;return g;}
inline const Site* nearby(Geo g,double extra=0){for(const auto& s:sites){if(std::abs(g.lat-s.centre.lat)>(s.radius+extra)/Planet{}.radius)continue;if(global::distance(g,s.centre)<s.radius+extra)return &s;}return nullptr;}
struct Feature {Geo at;double height,width;};
inline double hash(unsigned x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return double(x)/4294967295.;}
// Stable, globally anchored instances; only local instances are rendered.
inline const std::array<Feature,100>& forest(){static const auto f=[] {std::array<Feature,100> a{};for(unsigned i=0;i<a.size();++i){double x=(double(i%10)-4.5)*140+(hash(i*3+1)-.5)*65,z=(double(i/10)-4.5)*140+(hash(i*3+2)-.5)*65;auto g=surface(geology::offset(sites[0].centre,x,z));auto t=geography(g);if(t.land&&!t.ice&&!t.river&&!t.lake&&!infrastructure::clearVegetation(g))a[i]={g,8+hash(i*3+3)*13,2+hash(i+203)*3};}return a;}();return f;}
inline const std::array<Feature,24>& iceRidges(){static const auto f=[] {std::array<Feature,24> a{};for(unsigned i=0;i<a.size();++i){double x=(double(i%6)-2.5)*170,z=(double(i/6)-1.5)*230;auto g=surface(geology::offset(sites[1].centre,x,z));if(geography(g).ice&&geography(g).land)a[i]={g,3+hash(i+99)*6,15+hash(i+7)*15};}return a;}();return f;}
inline double geyserHeight(double epoch){double t=std::fmod(epoch,180.);if(t<0)t+=180.;return t<18?14*std::sin(pi*t/18):0;}
inline double springTemperature(const Site& s){return s.kind==Kind::Geyser?92.:s.kind==Kind::Spring?43.:0.;}
// A bounded topographic channel: start on the outer crater rim, then select
// the steepest downhill sample. Never route across water or uphill. No fluid solver.
struct LavaPath {std::array<Geo,81> points{};size_t count=0;};
inline LavaPath buildLava(const geology::Volcano& v){LavaPath p;Geo start{};double best=1e30;for(int i=0;i<16;++i){double a=2*pi*i/16;auto q=surface(geology::offset(v.vent,(v.crater+40)*std::cos(a),(v.crater+40)*std::sin(a)));auto t=geography(q);if(t.land&&!t.ice&&!t.river&&!t.lake&&q.alt<best){best=q.alt;start=q;}}if(best==1e30)return p;p.points[p.count++]=start;while(p.count<p.points.size()){auto from=p.points[p.count-1];Geo next=from;double low=from.alt-.05;for(int i=0;i<12;++i){double a=2*pi*i/12;auto q=surface(geology::offset(from,35*std::cos(a),35*std::sin(a)));if(global::distance(q,v.vent)>v.radius)continue;auto t=geography(q);if(t.land&&!t.ice&&!t.river&&!t.lake&&q.alt<low){low=q.alt;next=q;}}if(next.alt==from.alt)break;p.points[p.count++]=next;}return p;}
inline const std::array<LavaPath,2>& lavaPaths(){static const auto paths=[] {return std::array<LavaPath,2>{buildLava(geology::volcanoes[0]),buildLava(geology::volcanoes[1])};}();return paths;}
inline size_t activePoints(size_t i,double epoch){auto& v=geology::volcanoes[i];auto& p=lavaPaths()[i];double t=std::fmod(epoch+v.offsetHours*3600,v.cycleDays*86400);if(t<0)t+=v.cycleDays*86400;t/=3600;if(t<3||t>=24)return 0;double f=std::clamp((t-3)/6.,0.,1.);return std::min(p.count,size_t(std::ceil(p.count*f)));}
inline double lavaDistance(Geo g,double epoch){double d=1e20;for(size_t i=0;i<geology::volcanoes.size();++i){auto& v=geology::volcanoes[i];if(std::abs(g.lat-v.vent.lat)>.003||global::distance(g,v.vent)>v.radius+100)continue;auto n=activePoints(i,epoch);auto& p=lavaPaths()[i];for(size_t j=0;j<n;++j)d=std::min(d,global::distance(g,p.points[j]));}return d;}
inline bool blocksLava(Geo from,Geo to,double epoch){double d=lavaDistance(to,epoch);return d<25&&d+1e-5<lavaDistance(from,epoch);}
// Local cyclic tremor signal, not a structural or tectonic solver.
inline double tremor(Geo g,double epoch){auto h=geology::hazard(g,epoch);if(!h.site)return 0;return h.activity.tremor*std::exp(-h.range/8500.)*(.5+.5*std::sin(epoch*2.7));}
}
