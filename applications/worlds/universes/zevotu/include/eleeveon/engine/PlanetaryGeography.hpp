#pragma once
#include "PlanetaryFrame.hpp"
#include "VolcanicGeology.hpp"
#include "ContinentalInfrastructure.hpp"
#include "RegionalPlan.hpp"
#include "WorldCoasts.hpp"
#include <array>
#include <string_view>
namespace eleeveon::engine::planet {
// Versioned, deterministic body-fixed geography. No allocated global heightmap.
inline constexpr unsigned geographyVersion=1;
struct Continent {int id; const char* name; double latitude,longitude,eastRadius,northRadius; bool inhabited;};
inline constexpr double deg=pi/180.;
inline constexpr std::array<Continent,6> continents{{
 {1,"Averon",5*deg,25*deg,38*.94*deg,32*.94*deg,true},
 {2,"Norlith",35*deg,-65*deg,32*.94*deg,25*.94*deg,false},
 {3,"Velora",15*deg,115*deg,37*.94*deg,31*.94*deg,true},
 {4,"Sorevia",-37*deg,-65*deg,30*.94*deg,27*.94*deg,true},
 {5,"Theryn",-30*deg,170*deg,33*.94*deg,27*.94*deg,false},
 {6,"Iskarya",-pi/2,0,23*deg,23*deg,false}
}};
struct ContinentalFrame {Vec center,east,north;double eastScale,northScale;};
inline const std::array<ContinentalFrame,6>& continentalFrames(){static const auto frames=[] {std::array<ContinentalFrame,6> a{};for(size_t i=0;i<a.size();++i){const auto& c=continents[i];auto f=frame(Planet{}, {c.latitude,c.longitude,0});a[i]={f.up,f.east,f.south*(-1),std::tan(c.eastRadius),std::tan(c.northRadius)};}return a;}();return frames;}
inline double smooth01(double x){x=std::clamp(x,0.,1.);return x*x*(3-2*x);}
struct OffshoreIsland {Geo centre;double radius,height;int continent;};
inline constexpr std::array<OffshoreIsland,3> offshoreIslands{{{{0,-10*deg,0},720,105,1},{{.024*deg,-10.008*deg,0},420,58,1},{{-.016*deg,-10.025*deg,0},280,35,1}}};
inline double islandDistance(Geo g,const OffshoreIsland& i){auto a=position(Planet{}, {g.lat,g.lon,0}),b=position(Planet{},i.centre);return 2*Planet{}.radius*std::asin(std::clamp(norm(a-b)/(2*Planet{}.radius),0.,1.));}
struct Geography {int continent=0;bool land=false,ice=false,river=false,lake=false,authored=false,tributary=false,rapids=false;double elevation=0,waterElevation=0,coastalScore=0,moisture=0,temperature=0,geothermal=0,volcanic=0,flowEast=0,flowNorth=0,riverGrade=0;};
inline Geography geography(Geo g){
 auto d=position(Planet{}, {g.lat,g.lon,0})*(1./Planet{}.radius);
 const double x=d.x,y=d.y,z=d.z;
 Geography a;double best=-1000,u=0,v=0;int index=0;
 const auto& frames=continentalFrames();
 // Each continent has a distinct, irregular coastline in its own spherical chart.
 double coastNoise=.045*std::sin(22*x+11*y-8*z)+.025*std::cos(41*z-19*y+9*x);
 for(size_t i=0;i<frames.size();++i){const auto& f=frames[i];double forward=dot(d,f.center);if(forward<=.1)continue;
  double e=dot(d,f.east)/(forward*f.eastScale),n=dot(d,f.north)/(forward*f.northScale);
  double score=1-std::hypot(e,n)+coastNoise;
  if(score>best){best=score;index=int(i);u=e;v=n;}
 }
 a.coastalScore=best; a.land=best>0; a.continent=a.land?continents[index].id:0;
 double ridge=1-std::abs(std::sin(23*x+17*y-11*z)*std::cos(19*z-9*y));
 a.moisture=.5+.5*std::sin(12*x-7*z)*std::cos(9*y+3*z);
 a.geothermal=a.land?18*std::pow(std::max(0.,std::sin(31*x+17*z)*std::cos(27*y-13*z)),16.):0;
 a.elevation=a.land?smooth01(best/.14)*(120+3500*std::pow(std::clamp(best,0.,1.),.8)*(.22+.78*ridge*ridge)):0;
 // Major drainage corridors and freshwater basins, generated in the same
 // continental frame as the relief. This is a first-pass analytic drainage model,
 // not a globally solved watershed network or a collision surface.
 if(a.land&&index<5){
  // Analytic main stem and two joined tributaries. v increases upstream.
  // Heights follow a shared downstream grade, with a localized bedrock drop.
  double channel=.09*std::sin(5*v)+.035*std::sin(13*v);
  double derivative=.45*std::cos(5*v)+.455*std::cos(13*v);
  double width=.0009+.0014*std::clamp((.6-v)/1.6,0.,1.),offset=std::abs(u-channel);
  for(int branch=0;branch<2;++branch){double join=branch==0?-.42:.06, end=branch==0?.24:.64, side=branch==0?-1.:1.;
   if(v<join||v>end)continue;double t=(v-join)/(end-join),spread=.21*side;
   double centre=channel+spread*t*t,dist=std::abs(u-centre);
   if(dist<offset){offset=dist;derivative=.45*std::cos(5*v)+.455*std::cos(13*v)+2*spread*t/(end-join);a.tributary=true;}}
  double lakeDist=std::hypot((u-.09)/.052,(v-.18)/.038);
  a.lake=lakeDist<1&&best>.08;
  a.river=!a.lake&&v<.68&&offset<width*(a.tributary?.65:1.);
  double dropT=(v-.32)/.000035,drop=18*smooth01(dropT);
  double gradedV=std::min(v,.142)+std::max(0.,v-.218);
  double floor=std::max(0.,(gradedV+1)*380.+drop)*smooth01(best/.06);
  if(v<.68){double valley=smooth01(1-offset/.028);a.elevation=a.elevation*(1-valley)+(floor+std::max(0.,a.elevation-floor)*smooth01((offset-width)/.028))*valley;}
  const double lakeLevel=1.142*380.;
  if(lakeDist>=1&&lakeDist<1.25&&best>.08&&!a.river){double blend=smooth01((lakeDist-1)/.25);a.elevation=lakeLevel+(std::max(a.elevation,lakeLevel+2.)-lakeLevel)*blend;}
  if(a.lake){a.waterElevation=lakeLevel;a.elevation=lakeLevel;a.tributary=false;}
  else if(a.river){a.waterElevation=floor;a.elevation=floor;
   // Geographic downstream direction from the local continental tangent.
   const auto& cf=frames[index];auto local=frame(Planet{},g);
   Vec tangent=cf.north*(-cf.northScale)+cf.east*(-cf.eastScale*derivative);
   double east=dot(tangent,local.east),north=-dot(tangent,local.south),length=std::hypot(east,north);
   double gradient=(v>.142&&v<.218?0.:380.)+(dropT>0&&dropT<1?18*6*dropT*(1-dropT)/.000035:0.);
   a.riverGrade=gradient/std::max(1.,Planet{}.radius*length);a.rapids=a.riverGrade>.025;
   double velocity=std::clamp(.45+std::sqrt(Planet{}.surfaceGravity*a.riverGrade*15.),.45,4.5);
   if(length>1e-9){a.flowEast=velocity*east/length;a.flowNorth=velocity*north/length;}
  }else a.tributary=false;
 }
 // Preserve the exact original authored archipelago and its inland river. A
 // fixed 12 km coastal buffer separates it from the continental macro relief;
 // blend gradually to the macro model over the following 60 km.
 if(x>.9998){auto q=geoToAtlas(Planet{},g);double dx=std::max({0.,-q.x,q.x-region::sideMetres()}),dz=std::max({0.,-q.z,q.z-region::sideMetres()});double outside=std::hypot(dx,dz);
  if(region::inTarget({q.x,q.z})){
   static const eleeveon::engine::Terrain terrain(eleeveon::engine::worldCoasts());
   auto p=eleeveon::engine::Point2{float(region::metresToAtlas(q.x)),float(region::metresToAtlas(q.z))};
   a.authored=true;a.tributary=false;a.rapids=false;a.flowEast=a.flowNorth=a.riverGrade=0;a.land=false;for(const auto& c:eleeveon::engine::worldCoasts())if(eleeveon::engine::inside(p,c)){a.land=true;break;}
   auto water=eleeveon::engine::inlandWater(p.x,p.z);a.river=a.land&&water.depth>0;a.lake=false;a.elevation=terrain.height(p);a.waterElevation=a.river?water.surface:0;a.continent=a.land?1:0;a.geothermal=0;a.coastalScore=a.land?1:-1;
  }else if(outside<72000){double blend=smooth01((outside-12000)/60000.);double score=(a.coastalScore+1)*blend-1;a.coastalScore=score;a.land=score>0;a.continent=a.land?1:0;a.elevation=a.land?a.elevation*blend*smooth01(score/.08):0;a.river=a.lake=a.tributary=a.rapids=false;a.flowEast=a.flowNorth=a.riverGrade=0;a.waterElevation=0;a.geothermal*=blend;}
 }
 if(!a.land&&!a.authored){for(const auto& i:offshoreIslands){if(std::abs(g.lat-i.centre.lat)>.001)continue;double d=islandDistance(g,i);if(d<i.radius){a.land=true;a.continent=i.continent;a.elevation=i.height*smooth01(1-d/i.radius);a.coastalScore=(1-d/i.radius)*.001;break;}}}
 // Permanent polar coverage (land or sea); seasonal climate is a later layer.
 // Cartesian noise is continuous at poles and the antimeridian.
 a.ice=std::abs(y)>.75+.025*std::sin(13*x+5*z)+.012*std::cos(21*z-8*x);
 if(a.continent==5&&a.land&&!a.ice&&!a.river&&!a.lake&&!a.authored){for(const auto& v:geology::volcanoes){if(std::abs(g.lat-v.vent.lat)>v.radius/Planet{}.radius)continue;double d=geology::distance(v,g);if(d<v.radius){a.elevation+=geology::relief(v,d);a.volcanic=1-geology::smooth(d/v.radius);a.geothermal+=16*a.volcanic;}}}
 if(!a.authored){if(auto site=infrastructure::gradingSite(g)){double w=infrastructure::gradingWeight(*site,g);if(a.land&&a.continent==site->continent){a.elevation=infrastructure::gradedHeight(*site,g,a.elevation);if(w>.999999){a.river=a.lake=a.tributary=a.rapids=false;a.waterElevation=0;a.flowEast=a.flowNorth=a.riverGrade=0;}}}}
 a.temperature=294-52*std::abs(y)-.0065*a.elevation+3*std::sin(5*z+2*x)*std::cos(3*y)+a.geothermal;
 return a;
}
struct GeographyRGB {double r,g,b;};
inline GeographyRGB geographyColour(const Geography& a){
 if(a.ice){if(!a.land)return {175,211,226};if(a.elevation>2200)return {247,250,253};return {220,233,240};}
 if(!a.land||a.river||a.lake)return {42,100,147};
 if(a.authored){if(a.elevation<=.1)return {42,100,147};if(a.elevation<2)return {161,151,111};double ridge=std::clamp((a.elevation-35.)/80.,0.,1.);return {80+45*ridge,116-20*ridge,73+4*ridge};}
 if(a.volcanic>.05){double v=a.volcanic;return {85+36*(1-v),89+29*(1-v),82+20*(1-v)};}
 if(a.elevation<18)return {160,151,111};
 double alpine=std::clamp((a.elevation-1100)/2100.,0.,1.),dry=1-a.moisture;
 return {75+45*dry+32*alpine,128-35*dry-30*alpine,74-12*dry+23*alpine};
}
}
