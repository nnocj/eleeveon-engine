#pragma once
#include "PlanetaryGeography.hpp"
#include "GlobalPlanetSpec.hpp"
#include "RegionalWeather.hpp"
namespace eleeveon::engine::planet::marine {
enum class Water {Dry,Ocean,River,Lake,SeaIce};
enum class Habitat {None,ShallowReef,Kelp,OpenWater,DeepSea,Freshwater};
struct Sample {Water water=Water::Dry;Habitat habitat=Habitat::None;double surface=0,bed=0,depth=0,temperature=0,salinity=0,eastCurrent=0,northCurrent=0;bool rapids=false,tributary=false;bool navigable()const{return water==Water::Ocean||water==Water::River||water==Water::Lake;}};
inline const char* habitatName(Habitat h){switch(h){case Habitat::ShallowReef:return "Shallow reef";case Habitat::Kelp:return "Kelp / seagrass";case Habitat::OpenWater:return "Open ocean";case Habitat::DeepSea:return "Deep ocean";case Habitat::Freshwater:return "Freshwater";default:return "No aquatic habitat";}}
inline Sample sample(Geo g){auto a=geography(g);auto d=global::unit(g);Sample s;s.temperature=a.temperature;s.surface=a.waterElevation;s.bed=a.elevation;
 if(a.river||a.lake){s.water=a.river?Water::River:Water::Lake;double dep=a.river?2+4*(.5+.5*std::sin(1700*d.x+930*d.z)):8+24*(.5+.5*std::cos(700*d.x-900*d.y));if(a.authored){auto p=geoToAtlas(Planet{},g);auto w=inlandWater(float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z)));dep=w.depth;s.surface=w.surface;}s.depth=std::max(0.,dep);s.bed=s.surface-s.depth;s.habitat=Habitat::Freshwater;s.eastCurrent=a.flowEast;s.northCurrent=a.authored&&a.river?-.6:a.flowNorth;s.rapids=a.rapids;s.tributary=a.tributary;return s;}
 if(a.land)return s;
 s.water=a.ice?Water::SeaIce:Water::Ocean;s.surface=0;s.salinity=35;
 double shelf=smooth01(std::max(0.,-a.coastalScore)/.22),abyss=smooth01(std::max(0.,-a.coastalScore-.12)/.65);
 double ridge=900*std::pow(std::max(0.,std::sin(38*d.x+26*d.z)*std::cos(27*d.y-13*d.z)),5.);
 double trench=3500*std::pow(std::max(0.,std::sin(22*d.x-32*d.y+15*d.z)),14.)*abyss;
 double depth=2+180*shelf+3900*abyss+trench-ridge*abyss+12*std::sin(22000*d.x+17000*d.z)*std::cos(13000*d.y-9000*d.z)*shelf;
 for(const auto& i:offshoreIslands){if(std::abs(g.lat-i.centre.lat)>.002)continue;double r=islandDistance(g,i);if(r<i.radius+7000){double t=std::clamp((r-i.radius)/7000.,0.,1.);double local=1+150*t+35*t*std::sin(r/180.);depth=std::min(depth,local+(depth-local)*smooth01((r-i.radius-4000)/3000.));}}
 s.depth=std::clamp(depth,.15,8500.);s.bed=-s.depth;s.temperature=std::max(274.,a.temperature-std::min(22.,s.depth*.014));s.eastCurrent=.5*std::sin(9*d.z+4*d.y);s.northCurrent=.35*std::cos(6*d.x-8*d.y);
 s.habitat=a.ice?Habitat::DeepSea:s.depth<35&&s.temperature>290?Habitat::ShallowReef:s.depth<90?Habitat::Kelp:s.depth<2000?Habitat::OpenWater:Habitat::DeepSea;return s;}
inline Geo move(Geo g,double east,double north){auto f=frame(Planet{}, {g.lat,g.lon,0});auto p=f.origin+f.east*east-f.south*north;auto q=geographic(Planet{},p);q.alt=g.alt;return q;}
inline double pressurePa(double depth,double salinity=35){return Planet{}.pressure+(salinity>0?1025.:1000.)*Planet{}.surfaceGravity*std::max(0.,depth);}
// Local harmonic water surface. Uses the actual Lumera and Hunu orbital rates,
// but coastal resonance and meteorological forcing are deliberately approximated.
struct SurfaceMotion {double tide=0,wave=0,eastSlope=0,northSlope=0;double level()const{return tide+wave;}};
inline SurfaceMotion surfaceMotion(Geo g,const Sample& w,double seconds,double waveScale=1.){
 SurfaceMotion m;if(!w.navigable()||!std::isfinite(seconds))return m;
 const bool ocean=w.water==Water::Ocean;
 if(ocean){double spin=2*pi/Planet{}.rotationPeriod;double moon=space::orbitalLongitude(space::moonBody,seconds),star=space::orbitalLongitude(space::homeBody,seconds)+pi;
  double lat=std::cos(g.lat);m.tide=lat*lat*(.62*std::cos(2*(g.lon+seconds*spin-moon))+.25*std::cos(2*(g.lon+seconds*spin-star)));}
 auto u=global::unit(g);auto f=frame(Planet{},g);double amplitude=(ocean?.55:w.water==Water::Lake?.09:.04)*std::clamp(w.depth/5.,0.,1.)*waveScale;
 for(int i=0;i<3;++i){Vec axis=i==0?Vec{.6,.0,.8}:i==1?Vec{-.8,.6,0}:Vec{0,.8,.6};double wavelength=i==0?48.:i==1?23.:11.;double k=2*pi/wavelength;double a=amplitude/(i+1.);double phase=std::remainder(k*Planet{}.radius*dot(axis,u)-std::sqrt(Planet{}.surfaceGravity*k)*seconds,2*pi);m.wave+=a*std::sin(phase);m.eastSlope+=a*k*dot(axis,f.east)*std::cos(phase);m.northSlope-=a*k*dot(axis,f.south)*std::cos(phase);}
 return m;
}
inline double safeColumn(Geo g,const Sample& w,double seconds,double waveScale=1.){return std::max(0.,w.depth+std::min(0.,surfaceMotion(g,w,seconds,waveScale).level()));}
// Fixed survey sites with physical conservative collision envelopes. Wrecks
// and boulders sit on the sampled bed, not at arbitrary camera coordinates.
inline constexpr Geo deepStart{0,-16*deg,0};
enum class DiscoveryKind {Wreck,Boulder,Vent};
struct Discovery {const char* name;DiscoveryKind kind;Geo where;double radius;};
inline const std::array<Discovery,5>& discoveries(){static const auto objects=[](){
 std::array<Discovery,5> a{{{"Averon deep survey wreck",DiscoveryKind::Wreck,move(deepStart,0,65),8},
 {"Basalt boulder",DiscoveryKind::Boulder,move(deepStart,-36,38),5},
 {"Deep hydrothermal chimney",DiscoveryKind::Vent,move(deepStart,45,35),3},
 {"Coastal wreck",DiscoveryKind::Wreck,move(offshoreIslands[0].centre,1550,80),5},
 {"Coastal boulder",DiscoveryKind::Boulder,move(offshoreIslands[0].centre,1370,-60),2.5}}};
 for(auto& o:a){auto w=sample(o.where);o.where.alt=w.bed+o.radius;}return a;}();return objects;}
// All structures use the same local tangent frame for drawing and collision.
struct MarineBox {Geo origin;Vec centre,half;};
inline constexpr Geo harbourIsland=offshoreIslands[0].centre;
inline Geo harbourBerth(){return move(harbourIsland,1120,-100);}
inline Geo harbourPier(){return move(harbourIsland,880,-100);}
inline Geo rockArch(){auto g=move(deepStart,150,0);g.alt=sample(g).bed;return g;}
inline const std::array<MarineBox,3>& archBoxes(){static const auto a=[](){auto g=rockArch();return std::array<MarineBox,3>{{{g,{-18,13,0},{5,17,5}},{g,{18,13,0},{5,17,5}},{g,{0,29,0},{23,5,5}}}};}();return a;}
inline const std::array<MarineBox,5>& pierBoxes(){static const auto a=[](){auto g=harbourPier();std::array<MarineBox,5> b{};for(int i=0;i<5;++i){double x=-120+i*45;auto q=move(g,x,0);double bottom=std::min(0.,sample(q).bed);b[i]={g,{x,(bottom+2)/2,0},{2.5,(2-bottom)/2,3}};}return b;}();return a;}
inline MarineBox pierDeck(){return {harbourPier(),{-67.5,2,0},{162.5,.6,7}};}
inline bool boxClear(Geo g,const MarineBox& b,double radius){if(std::abs(g.lat-b.origin.lat)>.001||std::abs(g.lon-b.origin.lon)>.001)return true;auto q=frame(Planet{},b.origin).local(position(Planet{},g))-b.centre;double x=std::max(0.,std::abs(q.x)-b.half.x),y=std::max(0.,std::abs(q.y)-b.half.y),z=std::max(0.,std::abs(q.z)-b.half.z);return x*x+y*y+z*z>=radius*radius;}
// Two coastal terminals share the geographical model and physical pier geometry.
struct Port {const char* name;Geo island;double start;};
inline const std::array<Port,2> ports{{{"Averon Island Passenger Port",offshoreIslands[0].centre,650},{"Averon North Island Cargo Port",offshoreIslands[1].centre,250}}};
inline Geo portBerth(size_t i){return move(ports.at(i).island,1550,370);}
inline Geo portApproach(size_t i){return move(ports.at(i).island,1950,370);}
inline Geo fishingGround(){return move(ports[0].island,2100,950);}
inline const std::array<MarineBox,14>& portBoxes(){static const auto boxes=[](){std::array<MarineBox,14> a{};for(size_t i=0;i<ports.size();++i){auto o=move(ports[i].island,0,300);double start=ports[i].start; a[i*7]={o,{(start+1650)/2,3,0},{(1650-start)/2,.7,9}};for(int j=0;j<6;++j){double x=start+(1650-start)*j/5.;double bottom=std::min(0.,sample(move(o,x,0)).bed);a[i*7+j+1]={o,{x,(bottom+2.3)/2,0},{3,(2.3-bottom)/2,4}};}}return a;}();return boxes;}
inline bool obstacleClear(Geo g,double radius=5.){for(const auto& o:discoveries()){
 if(std::abs(g.lat-o.where.lat)>.001||std::abs(g.alt-o.where.alt)>o.radius+radius)continue;
 if(norm(position(Planet{},g)-position(Planet{},o.where))<o.radius+radius)return false;}for(const auto& b:archBoxes())if(!boxClear(g,b,radius))return false;for(const auto& b:pierBoxes())if(!boxClear(g,b,radius))return false;if(!boxClear(g,pierDeck(),radius))return false;for(const auto& b:portBoxes())if(!boxClear(g,b,radius))return false;return true;}
enum class VehicleProfile {Research,DeepSurvey,Boat,Ferry,Passenger,Cargo,Fishing};
struct MarineProfile {double depth,battery,oxygen,speed;};
inline constexpr MarineProfile profile(VehicleProfile p){return p==VehicleProfile::Passenger?MarineProfile{0,2400,0,10}:p==VehicleProfile::Cargo?MarineProfile{0,4200,0,8}:p==VehicleProfile::Fishing?MarineProfile{0,240,0,6}:p==VehicleProfile::DeepSurvey?MarineProfile{1200,480,16,6}:p==VehicleProfile::Ferry?MarineProfile{0,900,0,9}:p==VehicleProfile::Boat?MarineProfile{0,180,8,12}:MarineProfile{150,180,8,7};}
inline double hullRadius(VehicleProfile p){return p==VehicleProfile::Passenger?21.:p==VehicleProfile::Cargo?29.:p==VehicleProfile::Ferry?10.:p==VehicleProfile::Fishing?7.:5.;}
inline double bottomMargin(VehicleProfile p){return p==VehicleProfile::Cargo?5.:p==VehicleProfile::Passenger?4.:p==VehicleProfile::Ferry?3.:2.;}
inline double propulsionKW(VehicleProfile p){return p==VehicleProfile::Cargo?900.:p==VehicleProfile::Passenger?650.:p==VehicleProfile::Ferry?260.:p==VehicleProfile::Fishing?75.:95.;}
inline bool waterClear(Geo g,VehicleProfile p,double t,double waveScale=1.){auto w=sample(g);return w.navigable()&&!w.rapids&&safeColumn(g,w,t,waveScale)>=bottomMargin(p)&&obstacleClear({g.lat,g.lon,w.surface},hullRadius(p));}
struct Vehicle {Geo location{};bool active=false,submarine=true;double heading=0,speed=0,depth=0,elapsed=0;const char* status="Marine survey ready";
 static constexpr double maxDepth=150,clearance=2.,batteryCapacity=180.,oxygenCapacity=8.;
 // Depth is referenced to mean water level; the surface gauge includes waves/tide.
 VehicleProfile kind=VehicleProfile::Research;
 double verticalSpeed=0,ballast=0.5,targetDepth=0,batteryKWh=batteryCapacity,oxygenHours=oxygenCapacity,blowAir=1,heave=0,roll=0,pitch=0;bool emergency=false;
 bool regionalWeather=false;double weatherEpoch=0;
 double absoluteTime()const{return elapsed+(regionalWeather?weatherEpoch:0.);}
 weather::Snapshot atmospheric()const{return weather::at({location.lat,location.lon,0},absoluteTime());}
 double waveScale()const{return regionalWeather?weather::seaWaveScale(atmospheric()):1.;}
 std::array<double,2> current(const Sample& w)const{double e=w.eastCurrent,n=w.northCurrent;if(regionalWeather){auto a=atmospheric();double drift=.015*std::exp(-depth/4.);e+=a.windEast*drift;n+=a.windNorth*drift;}return {e,n};}
 bool begin(Geo g,bool sub=true){return begin(g,sub?VehicleProfile::Research:VehicleProfile::Boat);}
 bool begin(Geo g,VehicleProfile type){auto w=sample(g);if(!w.navigable()||w.rapids||safeColumn(g,w,0)<std::max(4.,bottomMargin(type)+2)||!obstacleClear({g.lat,g.lon,w.surface},hullRadius(type)))return false;*this={};active=true;kind=type;submarine=type==VehicleProfile::Research||type==VehicleProfile::DeepSurvey;batteryKWh=profile(kind).battery;oxygenHours=profile(kind).oxygen;location=g;depth=submarine?std::min(5.,safeColumn(g,w,0)-clearance):0.;targetDepth=depth;location.alt=w.surface-depth;return true;}
 bool blowBallast(){if(!active||!submarine||blowAir<.25||emergency||depth<=.05)return false;blowAir-=.25;emergency=true;targetDepth=0;return true;}
 bool step(double throttle,double turn,double dive,double dt){if(!active||!std::isfinite(dt)||dt<=0||!std::isfinite(throttle)||!std::isfinite(turn)||!std::isfinite(dive))return false;dt=std::min(dt,.1);elapsed+=dt;auto old=sample(location);const double clock=absoluteTime(),scale=waveScale();
  throttle=std::clamp(throttle,-1.,1.);turn=std::clamp(turn,-1.,1.);dive=std::clamp(dive,-1.,1.);
  double margin=hullRadius(kind),bottomClearance=bottomMargin(kind);bool powered=batteryKWh>0;double power=powered?(submarine?1.8:1.2)+std::pow(std::abs(throttle),3)*(submarine?65.:propulsionKW(kind)):0.;batteryKWh=std::max(0.,batteryKWh-power*dt/3600.);
  if(submarine){if(depth>1.5)oxygenHours=std::max(0.,oxygenHours-dt/3600.);else if(powered)oxygenHours=std::min(profile(kind).oxygen,oxygenHours+dt/1800.);if((oxygenHours<=.25||batteryKWh<=0)&&!emergency)blowBallast();}
  heading=std::remainder(heading+turn*(.12+.33*std::min(1.,std::abs(speed)/3.))*dt,2*pi);
  // Quadratic water resistance: terminal speed emerges from thrust/drag balance.
  double vmax=profile(kind).speed,drag=1.8/(vmax*vmax),thrust=powered?1.8*throttle:0.;double v=speed+(thrust-drag*speed*std::abs(speed))*dt;
  const double attenuation=std::exp(-depth/30.);auto flow=current(old);double east=v*std::sin(heading)+flow[0]*attenuation,north=v*std::cos(heading)+flow[1]*attenuation;
  auto q=move(location,east*dt,north*dt),mid=move(location,east*dt*.5,north*dt*.5);auto w=sample(q),m=sample(mid);
  double available=std::min({old.depth,w.depth,m.depth,safeColumn(location,old,clock,scale),safeColumn(q,w,clock,scale),safeColumn(mid,m,clock,scale)});
  // Hold depth with ballast trim rather than setting the position directly.
  // Ballast fraction is a normalized trim tank, not the fraction of hull mass.
  double requested=0,newVertical=0;
  if(submarine){double limit=std::max(0.,std::min(profile(kind).depth,available-clearance));if(powered&&!emergency)targetDepth=std::clamp(targetDepth+2*dive*dt,0.,limit);if(emergency)targetDepth=0;
   double goal=std::clamp((targetDepth-depth)*.65,-1.8,1.8);double desiredBallast=emergency?0.:std::clamp(.5+(goal-verticalSpeed)*.55,0.,1.);
   if(powered||emergency)ballast+=std::clamp(desiredBallast-ballast,-.35*dt,.35*dt);
   double accel=Planet{}.surfaceGravity*.09*(ballast-.5)-.28*verticalSpeed*std::abs(verticalSpeed);
   newVertical=std::clamp(verticalSpeed+accel*dt,-2.2,2.2);requested=std::clamp(depth+newVertical*dt,0.,profile(kind).depth);
   if(requested==0&&newVertical<0){newVertical=0;if(emergency){emergency=false;targetDepth=0;ballast=.5;}}
   if(requested==profile(kind).depth&&newVertical>0)newVertical=0;
  }
  q.alt=w.surface-requested;mid.alt=m.surface-(depth+requested)*.5;Geo vertical=location;vertical.alt=old.surface-requested;
  const bool objectClear=obstacleClear(q,margin)&&obstacleClear(mid,margin)&&obstacleClear(vertical,margin);
  const bool rapidClear=!w.rapids&&!m.rapids;
  bool hullClear=true;if(!submarine&&margin>10){for(int i=0;i<4;++i){double a=i*pi/2;auto edge=move(q,margin*std::sin(a),margin*std::cos(a));if(!waterClear(edge,kind,clock,scale)){hullClear=false;break;}}}
  const bool clear=hullClear&&objectClear&&rapidClear&&w.navigable()&&m.navigable()&&available>=bottomClearance&&requested<=available-bottomClearance;
  if(clear){speed=v;location=q;depth=requested;verticalSpeed=newVertical;status="Marine survey ready";}
  else {speed=0;const double localLimit=std::max(0.,std::min(old.depth,safeColumn(location,old,clock,scale))-clearance);if(submarine&&requested<=localLimit&&obstacleClear(vertical)){depth=requested;verticalSpeed=newVertical;}else{verticalSpeed=std::min(0.,newVertical);targetDepth=std::min(depth,localLimit);ballast=std::min(ballast,.5);}status=!objectClear?"Solid underwater obstacle - movement stopped":!rapidClear?"Steep river cascade - navigation blocked":"Shoal / seabed clearance - horizontal movement stopped";}
  auto at=sample(location);location.alt=at.surface-depth;auto motion=surfaceMotion(location,at,clock,scale);double a=std::exp(-depth/5.);double alpha=std::min(1.,dt*2.5);heave+=(motion.level()*a-heave)*alpha;pitch+=(std::atan(motion.eastSlope*std::sin(heading)+motion.northSlope*std::cos(heading))*a-pitch)*alpha;roll+=(std::atan(motion.eastSlope*std::cos(heading)-motion.northSlope*std::sin(heading))*a-roll)*alpha;
  if(emergency)status="Emergency ballast blow - ascending";else if(batteryKWh<=0)status="Battery exhausted - propulsion unavailable";else if(submarine&&oxygenHours<=.25)status="Oxygen reserve low - surface immediately";return clear;
 }
};
// Coarse, bounded forward sonar: reports sampled bottom/shore obstruction,
// not fabricated full acoustic propagation or a satellite fix below water.
struct Sonar {std::array<double,9> range{};double down=0;};
inline Sonar scan(const Vehicle& v){Sonar s;auto here=sample(v.location);s.down=std::max(0.,here.depth-v.depth);for(int i=0;i<9;++i){double a=v.heading+(i-4)*pi/12.;s.range[i]=180.;for(double r=10;r<=180;r+=10){auto g=move(v.location,r*std::sin(a),r*std::cos(a));auto w=sample(g);g.alt=w.surface-v.depth;if(!w.navigable()||w.rapids||w.depth<=v.depth+Vehicle::clearance||!obstacleClear(g,hullRadius(v.kind))){s.range[i]=r;break;}}}return s;}
inline Geo islandStart(){return move(offshoreIslands[0].centre,1250,0);}
inline Geo riverCascade(double v=.3200175){const auto& f=continentalFrames()[0];double u=.09*std::sin(5*v)+.035*std::sin(13*v);auto g=geographic(Planet{},f.center+f.east*(u*f.eastScale)+f.north*(v*f.northScale));g.alt=0;return g;}
inline Geo cascadeEdge(double fractionAcross,double progress){auto g=riverCascade(.32+.000035*std::clamp(progress,0.,1.));return move(g,fractionAcross*70.,0);}
inline constexpr Geo lakeStart{10*deg,28*deg,0},riverStart{2*deg,22*deg,0};
}
