#pragma once
#include "GlobalMapChart.hpp"
#include "FlightAerodynamics.hpp"
#include "RegionalWeather.hpp"
#include "PlanetaryGeography.hpp"
#include "FacilityLayout.hpp"
#include <array>
#include <limits>
namespace eleeveon::engine::planet::aviation_global {
// Planning profiles, NOT the existing regional jet or local flight dynamics.
struct Profile {const char* name;double cruise,minSpeed,maxSpeed,altitude,capacity,burn,reserve,runway;};
inline constexpr Profile profile(Class c){switch(c){
 case Class::Passenger:return {"Long-range passenger",250,150,265,11000,225000,2.45,2700,2700};
 case Class::Cargo:return {"Long-range cargo",245,155,260,10500,245000,2.65,2700,2800};
 case Class::PrivateJet:return {"Private long-range jet",230,105,245,11500,34000,.65,2700,1800};
 default:return {"Private light propeller",55,33,72,4500,170,.012,2700,700};}}
struct Airport {const char* code;const char* name;Geo location;double runway;bool sharedUse;};
inline constexpr int airportCount=1+int(infrastructure::sites.size());
inline std::array<Airport,airportCount> airports(){std::array<Airport,airportCount> a{};a[0]={"AVR","Averon Intercontinental Airport (shared runway)",atlasToGeo(Planet{},aerospaceRunwayX,aerospaceRunwayCenter,aerospaceRunwayElevation),aerospaceRunwayLength,true};for(int i=1;i<airportCount;++i){const auto& s=infrastructure::sites[i-1];a[i]={s.code,s.airport,infrastructure::at(s,infrastructure::runwayX,0),s.runwayLength,false};}return a;}
struct Plan {int from=-1,to=-1;Class type=Class::Passenger;Geo origin{},destination{};double distance=0,cruiseSeconds=0,tripFuel=0,requiredFuel=0;bool valid=false,runways=false;const char* reason="Invalid destination";};
inline bool validGeo(Geo g){return std::isfinite(g.lat)&&std::isfinite(g.lon)&&std::isfinite(g.alt)&&std::abs(g.lat)<=pi/2&&std::abs(g.lon)<=pi;}
inline Plan plan(int from,int to,Class type,Geo waypoint={}){Plan p;p.from=from;p.to=to;p.type=type;auto a=airports();if(from<0||from>=int(a.size())||to>=int(a.size())||to< -1||to==from)return p;if(to<0&&(type==Class::Passenger||type==Class::Cargo)){p.reason="Custom coordinates require a private profile";return p;}auto s=profile(type);p.origin=a[from].location;p.destination=to<0?waypoint:a[to].location;if(!validGeo(p.destination))return p;p.distance=global::distance(p.origin,p.destination);if(p.distance<2000){p.reason="Destination too close for cruise preview";return p;}p.cruiseSeconds=p.distance/s.cruise;p.tripFuel=p.cruiseSeconds*s.burn;p.requiredFuel=p.tripFuel*1.1+s.reserve*s.burn;p.runways=a[from].runway>=s.runway&&(to<0||a[to].runway>=s.runway);if(!p.runways){p.reason="Runway too short for selected profile";return p;}if(p.requiredFuel>s.capacity){p.reason="Insufficient range including reserve";return p;}p.valid=true;p.reason=to<0?"Cruise feasible; landing site unverified":"Cruise feasible; ground operations not activated";return p;}
struct Service {int from,to;Class type;double departure;};
// Six directional legs, two daily departures per direction (one passenger, one cargo).
inline constexpr std::array<Service,12> services=[] {std::array<Service,12> a{};int n=0;for(int i=0;i<3;++i)for(int j=0;j<3;++j)if(i!=j){a[n++]={i,j,Class::Passenger,double(6*3600+(i*2+j)*1800)};a[n++]={i,j,Class::Cargo,double(18*3600+(i*2+j)*1800)};}return a;}();
inline double nextDeparture(Service s,double epoch){if(!std::isfinite(epoch))return s.departure;double day=std::floor(epoch/86400)*86400;double t=day+s.departure;return t<epoch?t+86400:t;}
inline double wrap(double a){return std::remainder(a,2*pi);}
inline Geo advance(Geo g,double heading,double metres){auto f=frame(Planet{},g);auto tangent=f.east*std::sin(heading)-f.south*std::cos(heading);double a=metres/Planet{}.radius;auto v=f.up*std::cos(a)+tangent*std::sin(a);return {std::atan2(v.y,std::hypot(v.x,v.z)),std::atan2(v.z,v.x),g.alt};}
struct Controls {double turn=0,climb=0,throttle=0;};
enum class State { Idle, Departure, Cruise, ArrivalHold, FuelExhausted, TerrainConflict, ForcedContact };
struct Flight {
 Plan route{};Geo location{};double heading=0,speed=0,fuel=0,elapsed=0,travelled=0;bool automatic=true;State state=State::Idle;AeroState aero{};
 bool regionalWeather=false;double weatherEpoch=0,groundSpeed=0,groundTrack=0;
 double recoveryAltitude=0,contactSpeed=0,contactSink=0; bool emergencyContact=false;
 bool begin(Plan p){if(!p.valid)return false;route=p;auto s=profile(p.type);location=p.origin;location.alt=s.altitude;heading=chart::bearing(location,p.destination)*pi/180;speed=s.cruise;fuel=p.requiredFuel;elapsed=travelled=0;regionalWeather=false;weatherEpoch=0;groundSpeed=speed;groundTrack=heading;automatic=true;aero={};recoveryAltitude=contactSpeed=contactSink=0;emergencyContact=false;state=State::Cruise;return true;}
 double remaining()const{return global::distance(location,route.destination);}
 bool airborne()const{return state==State::Cruise||state==State::FuelExhausted;}
 bool setEngine(bool enabled){if(!airborne()||(enabled&&fuel<=0))return false;aero.engineEnabled=enabled;if(!enabled){aero.throttle=0;aero.thrust=0;}return true;}
 void setDirectPitch(bool enabled){aero.directPitch=enabled;aero.pitchCommand=aero.gamma+aero.alpha;}
 bool setFlaps(double fraction){if(!airborne()||!std::isfinite(fraction))return false;fraction=std::clamp(fraction,0.,1.);if(fraction>aero.flap&&speed>profile(route.type).cruise*.8)return false;aero.flap=fraction;return true;}
 double glideRange()const{auto s=aeroSpec(route.type);double clearance=std::max(0.,location.alt-geography(location).elevation);return clearance/(2*std::sqrt((s.cd0+.025*aero.flap)*s.induced));}
 static double surface(Geo g){auto a=geography(g);auto p=geoToAtlas(Planet{},g);if(a.authored&&aerospacePavement(float(p.x),float(p.z)))return aerospaceRunwayElevation;return std::max(a.elevation,a.waterElevation);}
 double reserveFuel()const{return profile(route.type).reserve*profile(route.type).burn;}
 void step(double seconds,Controls input={}){
  if(!std::isfinite(seconds)||seconds<=0||!airborne())return;
  if(!std::isfinite(input.turn)||!std::isfinite(input.climb)||!std::isfinite(input.throttle))input={};
  seconds=std::min(seconds,240.);auto s=profile(route.type);
  while(seconds>1e-9&&airborne()){
   double dt=std::min((!aero.engineEnabled||(!automatic&&aero.directPitch))?.1:1.,seconds);seconds-=dt;
   if(fuel<=0){fuel=0;state=State::FuelExhausted;aero.engineEnabled=false;}
   double goal=chart::bearing(location,route.destination)*pi/180;auto prior=aero;
   double windE=0,windN=0;if(regionalWeather){auto w=weather::at(location,weatherEpoch+elapsed);windE=w.windEast;windN=w.windNorth;if(automatic)goal=wrap(goal+weather::windCrab(goal,speed*std::cos(aero.gamma),w));}
   auto integrate=[&](double t){aero=prior;return aeroStep(aero,route.type,fuel,s.capacity,s.cruise,recoveryAltitude>0?recoveryAltitude:s.altitude,s.maxSpeed,s.burn,speed,location.alt,wrap(goal-heading),automatic,input.turn,input.climb,input.throttle,t);};
   auto motion=integrate(dt);bool exhausted=fuel>0&&motion.burn>=fuel;
   if(exhausted){double lo=0,hi=dt;for(int i=0;i<28;++i){double mid=(lo+hi)*.5;if(integrate(mid).burn<fuel)lo=mid;else hi=mid;}dt=hi;motion=integrate(dt);}
   auto old=location;double oldSpeed=speed,oldFuel=fuel;heading=wrap(heading+motion.headingDelta);speed=motion.speed;
   double east=motion.horizontal*std::sin(heading)+windE*dt,north=motion.horizontal*std::cos(heading)+windN*dt;
   double displacement=std::hypot(east,north);groundSpeed=displacement/dt;groundTrack=std::atan2(east,north);
   auto next=advance(location,groundTrack,displacement);next.alt=location.alt+motion.vertical;
   fuel=exhausted?0:std::max(0.,fuel-motion.burn);elapsed+=dt;travelled+=displacement;location=next;
   if(!aero.engineEnabled||state==State::FuelExhausted||exhausted){
    // Contact is an outcome, not a successful landing: the glide controller does
    // not yet provide a verified flare, gear or survivable off-runway rollout.
    if(next.alt<=surface(next)){double lo=0,hi=1;for(int i=0;i<30;++i){double u=(lo+hi)*.5;auto g=global::interpolate(old,next,u);if(g.alt>surface(g))lo=u;else hi=u;}location=global::interpolate(old,next,hi);location.alt=surface(location);travelled-=displacement*(1-hi);elapsed-=dt*(1-hi);fuel=std::max(0.,oldFuel-motion.burn*hi);contactSpeed=oldSpeed+(speed-oldSpeed)*hi;contactSink=std::max(0.,-motion.vertical/dt);speed=contactSpeed;emergencyContact=true;state=State::ForcedContact;break;}
   }else if(next.alt<=geography(next).elevation+150){state=State::TerrainConflict;break;}
   if(exhausted){fuel=0;state=State::FuelExhausted;aero.engineEnabled=false;aero.throttle=0;aero.thrust=0;break;}
   if(state==State::Cruise&&aero.engineEnabled&&remaining()<=1500&&(recoveryAltitude<=0||location.alt>=recoveryAltitude-50)){recoveryAltitude=0;state=State::ArrivalHold;break;}
  }
 }

};
inline const char* label(State s){switch(s){case State::Departure:return "Departure preview";case State::Cruise:return "Cruise navigation";case State::ArrivalHold:return "Arrival boundary - approach not implemented";case State::FuelExhausted:return "Fuel exhausted - emergency glide";case State::ForcedContact:return "Forced surface contact - landing not verified";case State::TerrainConflict:return "Terrain clearance lost - preview stopped";default:return "Flight planning";}}
}
