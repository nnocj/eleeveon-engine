#pragma once
#include "PlanetaryFrame.hpp"
#include "FacilityLayout.hpp"
#include <array>
namespace eleeveon::engine::planet::infrastructure {
struct Site {int continent;const char* name;const char* airport;const char* code;Geo centre;double runwayLength;};
inline constexpr std::array<Site,5> sites{{
 {3,"Velora Haven","Velora Haven International Airport","VHI",{25*pi/180,130*pi/180,526},aerospaceRunwayLength},
 {4,"Sorevia Vale","Sorevia Vale Airport","SVA",{-22*pi/180,-70*pi/180,610},aerospaceRunwayLength},
 {2,"Norlith Research Base","Norlith Research Airport","NRA",{43*pi/180,-77*pi/180,764},aerospaceRunwayLength},
 {5,"Theryn Research Base","Theryn Research Airport","TRA",{-22*pi/180,158*pi/180,637},aerospaceRunwayLength},
 {6,"Iskarya Polar Base","Iskarya Polar Airport","IPA",{-82*pi/180,0,760},aerospaceRunwayLength}
}};
inline constexpr double core=2000,blend=500,runwayX=-1000,taxiX=-830,runwayWidth=aerospaceRunwayWidth;
struct XY{double x,z;};
inline XY local(const Site& s,Geo g){auto f=frame(Planet{},s.centre);auto p=f.local(position(Planet{},{g.lat,g.lon,s.centre.alt}));return {p.x,p.z};}
inline Geo at(const Site& s,double x,double z,double height=0){auto f=frame(Planet{},s.centre);auto g=geographic(Planet{},f.global({x,0,z}));g.alt=s.centre.alt+height;return g;}
inline const Site* nearby(Geo g,double margin=0){for(const auto& s:sites){if(std::abs(g.lat-s.centre.lat)>.002+margin/Planet{}.radius)continue;auto p=local(s,g);if(std::abs(p.x)<=core+blend+margin&&std::abs(p.z)<=std::max(core+blend,s.runwayLength*.5+300.)+margin)return &s;}return nullptr;}
// Flat airport grounds and a clear strip extending 5 km past each runway end.
inline constexpr double approachHalfWidth=1400., approachExtension=5000., approachBlend=2000.;
inline double gradingWeight(const Site& s,Geo g){auto p=local(s,g);auto smooth=[](double v){v=std::clamp(v,0.,1.);return v*v*(3.-2.*v);};
 double base=smooth((core+blend-std::max(std::abs(p.x),std::abs(p.z)))/blend);
 double cross=smooth((approachHalfWidth+approachBlend-std::abs(p.x-runwayX))/approachBlend);
 double along=smooth((s.runwayLength*.5+approachExtension+approachBlend-std::abs(p.z))/approachBlend);
 return std::max(base,cross*along);
}
inline const Site* gradingSite(Geo g){for(const auto& s:sites){if(std::abs(g.lat-s.centre.lat)>.0025)continue;if(gradingWeight(s,g)>0.)return &s;}return nullptr;}
inline bool clearVegetation(Geo g){auto s=gradingSite(g);return s&&gradingWeight(*s,g)>.001;}
inline double gradedHeight(const Site& s,Geo g,double natural){return natural+(s.centre.alt-natural)*gradingWeight(s,g);}
enum class Kind {Runway,Taxiway,Apron,Road,Terminal,Hangar,Tower,House,Commercial,Utility};
struct Rect {double x,z,w,d,h;Kind kind;bool contains(XY p,double margin=0)const{return std::abs(p.x-x)<=w*.5+margin&&std::abs(p.z-z)<=d*.5+margin;}};
inline bool building(Kind k){return k>=Kind::Terminal;}
// All dimensions in SI metres, in a shared local east/south chart. Runway
// and taxiway junctions overlap; terminal access does not cross the runway.
inline std::array<Rect,16> surfaces(const Site& s){double half=s.runwayLength/2;return {{
 {runwayX,0,runwayWidth,s.runwayLength,0,Kind::Runway},
 {taxiX,0,24,s.runwayLength-100,0,Kind::Taxiway},
 {(runwayX+taxiX)/2,-half+80,194,24,0,Kind::Taxiway},
 {(runwayX+taxiX)/2,half-80,194,24,0,Kind::Taxiway},
 {-620,0,444,600,0,Kind::Apron},
 {-330,0,136,24,0,Kind::Road},
 {-260,650,18,1324,0,Kind::Road},
 {800,650,2138,18,0,Kind::Road},
 {800,-650,2138,18,0,Kind::Road},
 {200,0,18,1318,0,Kind::Road},
 {800,0,18,1318,0,Kind::Road},
 {1400,0,18,1318,0,Kind::Road},
 {800,0,1218,18,0,Kind::Road},
 {-260,-325,18,674,0,Kind::Road},
 {-300,-650,98,18,0,Kind::Road},
 {-380,0,100,24,0,Kind::Road}
 }};}
inline std::array<Rect,29> structures(){std::array<Rect,29> b{};size_t n=0;b[n++]={-335,95,92,120,12,Kind::Terminal};b[n++]={-540,-390,110,90,16,Kind::Hangar};b[n++]={-355,-180,22,22,32,Kind::Tower};b[n++]={-100,850,60,45,9,Kind::Utility};b[n++]={1500,850,72,60,10,Kind::Utility};for(int row=0;row<4;++row)for(int col=0;col<6;++col){double x=std::array<double,6>{350,560,980,1190,1550,1760}[col];double z=-460+row*280;b[n++]={x,z,48+double(col%3)*7,45+double(row%2)*9,6+double((row+col)%3)*3,(row==1||row==2)?Kind::Commercial:Kind::House};}return b;}
inline bool blocked(Geo g,double margin=.45){auto s=nearby(g);if(!s)return false;auto p=local(*s,g);for(auto b:structures())if(b.contains(p,margin))return true;return false;}
inline Geo entrance(const Site& s){return at(s,-320,0);}
inline Geo runwayThreshold(const Site& s,bool north){return at(s,runwayX,(north?-1:1)*s.runwayLength/2);}
}
