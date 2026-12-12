#pragma once
#include <array>
#include "CivilLandingGuidance.hpp"
#include "CivilRunwayTrack.hpp"
#include "CivilAutoLanding.hpp"
#include "CivilFlightProtection.hpp"
#include "AircraftPhysics.hpp"
#include "FlightAssist.hpp"
#include "IntercontinentalPresentation.hpp"
#include "ContinentalAirportServices.hpp"
#include "RegionalWeather.hpp"
namespace eleeveon::engine {
// One flight state; the authored region and the spherical terrain use different
// coordinate charts, never different aircraft physics or a scripted itinerary.
struct CivilFlightWorld {
 bool remote=false; bool parked=false;
 planet::Geo location{};
 int pace=0, activeRate=1;
 CivilLandingGuidance landing{};
 mutable CivilRunwayTrack gpsRunway{};
 CivilAutoLanding autoLand{};
 CivilFlightProtection protection{};
 // Display state is independent of the safety/acceleration advisory. Retain a
 // live airport reference through temporary heading changes and chart handoffs.
 CivilLandingGuidance displayedLanding{};
 bool landingGuideVisible=true;
 void toggleLandingGuide(){landingGuideVisible=!landingGuideVisible;}
 void clearLandingGuide(){displayedLanding={};}
 template<class Floor> void updateLandingGuide(const AircraftPhysics& a,planet::Geo here,AircraftAir air,double elevation,double visibility,bool hazard,Floor floor){
  using G=CivilLandingGuidance;
  if(a.damaged||(a.grounded&&(!wasAirborne||a.measure(air).groundSpeed<5.))){clearLandingGuide();return;}
  if(landing.stage!=G::None){displayedLanding=landing;return;}
  if(displayedLanding.stage==G::None)return;
  displayedLanding=G::evaluate(a,here,air,elevation,visibility,hazard,wasAirborne,displayedLanding.airport,gpsRunway.selected,gpsRunway.side);
  displayedLanding.screenTerrain(here,a,floor);
 }
 bool wasAirborne=false;
 bool manualArrival=false;
 static bool arrivalZone(planet::Geo g,double altitude,double civilElevation=3.){
  using namespace planet;auto near=[&](Geo c){double d=global::distance(g,c);return d<4000.||(d<12000.&&altitude-c.alt<1800.);};
  for(const auto& ap:aviation_global::airports())if(near(ap.location))return true;
  return near(atlasToGeo(Planet{},runwayX,runwayCenter,civilElevation));
 }
 void updateArrivalAuthority(FlightAssist& hold,const AircraftPhysics& a,planet::Geo g,double civilElevation,bool otherAuto){
  manualArrival=!a.grounded&&arrivalZone(g,a.position.y,civilElevation);
  if(manualArrival&&!autoLand.active()&&!otherAuto){if(!fastDescent)hold.active=false;terrainClimb=false;}
 }
 double groundAltitude=0,aheadAltitude=0; bool terrainClimb=false;
 bool fastDescent=false; double descentTarget=0.;
 enum class Limit { None, Ground, Manual, Engine, Stall, Clearance, Hold, Airport, Weather, Local, Work, Settling, AutoLanding };
 Limit limit=Limit::None;
 static constexpr double cruiseClearance=500., lowCruiseClearance=60., approachClearance=1000., climbReserve=700.;
 static int clearanceRate(double agl,int requested){return std::min(requested,agl>=cruiseClearance?960:agl>=lowCruiseClearance?480:agl>=30.?8:1);}
 static double throttleAxis(bool increase,bool decrease){return double(increase)-double(decrease);}
 // Game-time takeoff boost, not extra thrust. Only the pilot's positive rotation
 // command at high power on a straight runway authorizes the 4x ground roll.
 static constexpr int takeoffPace=4;
 static bool alignedRunway(double x,double z,double cx,double cz,double width,double length,const AircraftPhysics& a){
  if(std::abs(x-cx)>width*.5-7.||std::abs(z-cz)>length*.5)return false;
  if(std::abs(a.forward.x)>.12||std::abs(a.forward.z)<.98)return false;
  if(std::abs(a.velocity.x)>std::max(2.,std::abs(a.velocity.z)*.12))return false;
  const double remaining=length*.5-(z-cz)*(a.forward.z>=0?1.:-1.);
  return remaining>std::max(100.,a.telemetry.groundSpeed*3.);
 }
 static bool localTakeoffRunway(const AircraftPhysics& a){
  return alignedRunway(a.position.x,a.position.z,runwayX,runwayCenter,runwayWidth,runwayLength,a)||alignedRunway(a.position.x,a.position.z,aerospaceRunwayX,aerospaceRunwayCenter,aerospaceRunwayWidth,aerospaceRunwayLength,a);
 }
 static bool regionalTakeoffRunway(const AircraftPhysics& a,planet::Geo g){
  using namespace planet::infrastructure;auto site=nearby(g);if(!site)return false;
  auto xy=local(*site,g);return alignedRunway(xy.x,xy.z,planet::infrastructure::runwayX,0.,planet::infrastructure::runwayWidth,site->runwayLength,a);
 }
 static bool boostTakeoff(const AircraftPhysics& a,const AircraftInput& in,bool engine,bool runway,bool hazardous){
  return engine&&runway&&!hazardous&&a.grounded&&!a.damaged&&in.throttle>=.85&&in.pitch>0.&&in.brake<.1&&!in.reverse&&std::abs(in.yaw)<.01&&std::abs(in.roll)<.01;
 }
 // The arrival-zone handoff is for accelerated airborne flight only. Breaking
 // an ordinary ground/1x frame after one substep drops simulated time.
 static bool arrivalHandoff(const AircraftPhysics& a,int rate,bool descent,bool manualArrival,bool inZone){return rate>1&&!a.grounded&&!descent&&!manualArrival&&inZone;}

 static const char* limitName(Limit v){switch(v){case Limit::Ground:return "ground operations";case Limit::Manual:return "manual control";case Limit::Engine:return "engine / damage";case Limit::Stall:return "stall recovery";case Limit::Clearance:return "terrain clearance";case Limit::Hold:return "hold not engaged (J)";case Limit::Airport:return "airport approach";case Limit::Weather:return "hazardous weather";case Limit::Local:return "local terrain";case Limit::Work:return "frame processing limit";case Limit::Settling:return "stabilizing cruise";case Limit::AutoLanding:return "automatic approach / landing pace";default:return "";}}
 double clock=0;
 static constexpr std::array<int,5> rates{{1,8,64,480,960}};
 // Game-time cap for adverse-weather cruise, not an increase in aircraft speed.
 // Apply after other restrictions; never raise a lower safety limit.
 static constexpr int hazardousWeatherCap=rates.back()/2;
 static int weatherRate(int allowed,bool hazardous){return hazardous?std::min(allowed,hazardousWeatherCap):allowed;}
 static bool applyWeatherCap(int& rate,double& remaining,double elapsed,double wall,bool hazardous){
  const int capped=weatherRate(rate,hazardous);
  if(capped==rate)return false;
  rate=capped;remaining=std::min(remaining,std::max(0.,requestedSeconds(wall,rate)-elapsed));return true;
 }
 static constexpr double airportGuardMetres=5000., workBudgetSeconds=.016;
 static double frameBudget(double wall){return std::clamp(wall*.55,workBudgetSeconds,.060);}
 static double requestedSeconds(double wall,int rate){return std::clamp(wall,0.,.5)*rate;}
 // Recovery is deliberately independent of local airport collision/render bounds.
 // Airport zero is the authored Averon intercontinental runway; the remaining
 // indices correspond to the regional infrastructure sites.
 static int recoveryAirport(planet::Geo g){
  const auto airports=planet::aviation_global::airports();
  int best=0;double distance=global::distance(g,airports[0].location);
  for(int i=1;i<int(airports.size());++i){double d=global::distance(g,airports[i].location);if(d<distance){best=i;distance=d;}}
  return best;
 }
 static bool airportGuard(planet::Geo g){for(const auto& ap:planet::aviation_global::airports())if(std::abs(g.lat-ap.location.lat)<airportGuardMetres/planet::Planet{}.radius&&global::distance(g,ap.location)<airportGuardMetres)return true;return false;}
 static bool weatherGuard(const planet::weather::Snapshot& w){using C=planet::weather::Condition;return w.condition==C::Storm||w.condition==C::Blizzard||w.visibility<1500.;}
 static int deliveredRate(double simulated,double frameSeconds,int allowed){return frameSeconds>0?std::clamp(int(std::lround(simulated/frameSeconds)),0,allowed):0;}
 void reset(){*this={};}
 void cycle(){pace=(pace+1)%int(rates.size());}
 // A key press is a selection, not a safety permission.
 bool selectPace(const AircraftPhysics& a,bool engine,bool automatic=false){if((a.grounded&&!automatic)||a.damaged||!engine)return false;cycle();return true;}
 // Explicit automatic flight uses the normal solver and fresh control commands
 // for every substep. Never use the cruise extrapolator during landing.
 int automaticRate(const AircraftPhysics& a,AircraftAir air,bool intercept,bool taxi,bool hazardous)const{
  if(a.damaged)return 1;
  if(a.grounded)return taxi?std::min(rates[pace],8):1;
  auto t=a.measure(air);double agl=a.position.y-air.groundHeight;
  if(t.stalled||t.airspeed<30.||agl<=80.)return 1;
  return std::min(rates[pace],intercept&&agl>150.&&!hazardous?64:8);
 }
 static double automaticStep(double remaining,const AircraftPhysics& a,AircraftAir air){
  return std::min(remaining,a.grounded||a.position.y-air.groundHeight<=80.?.025:.1);
 }
 void beginAutomatic(){int selected=pace;cancel();pace=selected;}
 static bool restrictFrameRate(int cap,int& rate,double& remaining,double elapsed,double wall){
  if(cap>=rate)return false;
  rate=cap;remaining=std::min(remaining,std::max(0.,requestedSeconds(wall,rate)-elapsed));return true;
 }
 void cancel(){pace=0;activeRate=1;limit=Limit::None;terrainClimb=false;fastDescent=false;descentTarget=0.;}
 Limit restriction(const AircraftPhysics& a,double ground,bool hold,bool manual,bool engine) const{
  if(a.grounded)return Limit::Ground;
  if(a.damaged||!engine)return Limit::Engine;
  if(manual)return Limit::Manual;
  if(a.telemetry.stalled)return Limit::Stall;
  if(!fastDescent&&a.position.y-ground<lowCruiseClearance)return Limit::Clearance;
  if(!hold&&!manualArrival)return Limit::Hold;
  return Limit::None;
 }
 int rate(const AircraftPhysics& a,double ground,bool hold,bool manual,bool engine) const{
  auto why=restriction(a,ground,hold,manual,engine);
  if(why==Limit::None)return fastDescent?descentRate(a,ground):clearanceRate(a.position.y-ground,rates[pace]);
  if(why==Limit::Hold||why==Limit::Clearance)return std::min(8,clearanceRate(a.position.y-ground,rates[pace]));
  return 1;
 }
 // The assisted physics adds pitch*4 to climbTarget. Explicit pilot commands
 // replace (rather than add to) automatic throttle-based climb demand.
 static void manualVertical(const AircraftPhysics& a,AircraftInput& in,AircraftAir air){
  if(a.grounded||in.pitch==0.)return;
  const double direction=std::clamp(in.pitch,-1.,1.);
  const double clearance=a.position.y-air.groundHeight;
  const double descent=clearance<30.?2.5:5.;
  in.climbTarget=direction*(direction<0.?descent:4.);
  in.pitch=0.; // avoid counting the same arrow input twice in the servo
 }
 static bool canHold(const AircraftPhysics& a,AircraftAir air){return !a.grounded&&!a.damaged&&a.position.y-air.groundHeight>=lowCruiseClearance&&!a.measure(air).stalled&&a.measure(air).airspeed>=32;}
 // Pilot-requested descent: normal aerodynamic integration, accelerated game time.
 static constexpr int descentPace=2; // Default 64x; T selects 8x, 64x or 480x.
 void cycleDescentPace(){pace=pace>=3||pace<1?1:pace+1;}
 static constexpr double descentReserve=40., descentStopMargin=10.;
 // Explicit descent is independent of the cruise clearance requirement.
 int descentRate(const AircraftPhysics& a,double ground)const{
  const double agl=a.position.y-ground;
  const double remaining=std::min(agl-descentReserve,a.position.y-descentTarget);
  // 480x is available even at low altitude, but taper near the actual target.
  if(remaining<=descentStopMargin)return 1;
  const int cap=remaining<=40.?8:remaining<=100.?64:480;
  return std::min(cap,rates[std::clamp(pace,1,3)]);
 }
 template<class Floor> static double descentTerrainAhead(planet::Geo here,const AircraftPhysics& a,double ground,Floor floor){
  double high=ground, speed=std::hypot(a.velocity.x,a.velocity.z);
  const double seconds=std::clamp((a.position.y-ground)/3.,12.,60.);
  for(double f:{.125,.25,.5,.75,1.})high=std::max(high,floor(planet::aviation_global::advance(here,std::atan2(a.velocity.x,-a.velocity.z),speed*seconds*f)));
  return high;
 }
 void stopDescent(const AircraftPhysics& a,FlightAssist& hold){
  if(!fastDescent)return;
  hold.altitude=a.position.y;hold.active=false;
  cancel();
 }
 bool toggleDescent(const AircraftPhysics& a,FlightAssist& hold,AircraftAir air,bool manual,bool engine){
  if(fastDescent){stopDescent(a,hold);return false;}
  if(manual||!engine||a.position.y-air.groundHeight<=descentReserve+descentStopMargin||!hold.engage(a,air))return false;
  fastDescent=true;pace=descentPace;descentTarget=a.position.y;return true;
 }
 bool planDescent(const AircraftPhysics& a,FlightAssist& hold,AircraftAir air,double ahead,bool manual,bool engine){
  if(!fastDescent)return false;
  if(manual||!engine||!hold.active||a.grounded||a.damaged||a.measure(air).stalled){stopDescent(a,hold);return false;}
  descentTarget=std::max(air.groundHeight,ahead)+descentReserve;
  // Landing guide is advisory during explicitly requested descent.
  // Never raise the target to climb or chase a distant glide path.
  if(a.position.y<=descentTarget+descentStopMargin){stopDescent(a,hold);return false;}
  hold.altitude=descentTarget;return true;
 }
 bool descentReached(const AircraftPhysics& a,FlightAssist& hold){
  if(!fastDescent)return false;
  if(a.grounded||a.damaged||a.telemetry.stalled||!hold.active||a.position.y<=descentTarget+descentStopMargin){stopDescent(a,hold);return true;}
  return false;
 }
 // Look ahead along the actual ground track, not the aircraft nose or GPS route.
 template<class Floor> static double terrainAhead(planet::Geo here,const AircraftPhysics& a,double ground,Floor floor){
  double high=ground;double hd=std::atan2(a.velocity.x,-a.velocity.z);
  if(std::hypot(a.velocity.x,a.velocity.z)<1)return high;
  for(double d:{150.,300.,600.,1200.,2000.,4000.,6000.,8000.,10000.,12000.,14000.,16000.,18000.,20000.,22000.,24000.})
   high=std::max(high,floor(planet::aviation_global::advance(here,hd,d)));
  return high;
 }
 // Only the pilot-selected accelerated cruise may raise the altitude hold.
 // Never teleport the aircraft, lower an existing target, or interfere with an arrival.
 void protectCruise(const AircraftPhysics& a,FlightAssist& hold,AircraftAir air,double ahead,bool manual,bool engine,bool /*hazard*/){
  groundAltitude=air.groundHeight;aheadAltitude=std::max(groundAltitude,ahead);terrainClimb=false;
  if(manualArrival||fastDescent||pace<2||manual||!engine||a.grounded||a.damaged||landing.stage!=CivilLandingGuidance::None)return;
  auto telemetry=a.measure(air);
  if(telemetry.stalled||telemetry.airspeed<32||a.position.y-groundAltitude<30)return;
  if(!hold.active&&!hold.engage(a,air))return;
  if(aheadAltitude>groundAltitude+50.&&a.position.y-aheadAltitude<cruiseClearance+100.)hold.altitude=std::max(hold.altitude,aheadAltitude+climbReserve);
  terrainClimb=hold.altitude-a.position.y>25.&&a.position.y-aheadAltitude<climbReserve;
 }
 int terrainRate(int permitted)const{return terrainClimb?std::min(8,permitted):permitted;}
 static bool solidGround(planet::Geo g){
  using namespace planet;using aviation_global::RunwayArrival;
  for(int i=0;i<aviation_global::airportCount;++i){if(std::abs(g.lat-aviation_global::airports()[i].location.lat)<.002&&RunwayArrival::pavement(i,g))return true;}
  auto geo=geography(g);return (geo.land||geo.ice)&&!geo.river&&!geo.lake;
 }
 static bool approachGuard(planet::Geo g,double clearance){return clearance<approachClearance&&airportGuard(g);}
 static bool steady(const AircraftPhysics& a,const FlightAssist& hold,AircraftAir air){auto t=a.measure(air);return hold.active&&!a.grounded&&!a.damaged&&!t.stalled&&t.airspeed>=32&&std::abs(t.verticalSpeed)<1.5&&std::abs(a.roll())<.12&&std::abs(hold.altitude-a.position.y)<25&&std::abs(std::remainder(hold.heading-a.yaw(),2*planet::pi))<.12&&a.position.y-air.groundHeight>=lowCruiseClearance;}
 // A cruise-only multirate integrator: retain the ordinary aerodynamic solver
 // for a short correction, then propagate the settled velocity/altitude over
 // a bounded geographical segment. Never use this on the ground or in manual flight.
 static double cruiseSpan(const AircraftPhysics& a,double remaining){return std::min({remaining,8.,300./std::max(1.,std::hypot(a.velocity.x,a.velocity.z))});}
 static double advanceHeldCruise(AircraftPhysics& a,FlightAssist& hold,AircraftInput in,AircraftAir air,double span){
  const double physics=std::min(span,.25);a.step(physics,in,air);
  if(span<=physics||!steady(a,hold,air))return physics;
  double extra=span-physics;auto velocity=a.velocity;
  a.position.x+=velocity.x*extra;a.position.z+=velocity.z*extra;
  // Prevent extrapolated vertical oscillation from accumulating over long cruises.
  const double error=hold.altitude-a.position.y;
  a.position.y+=std::clamp(error,-extra*.8,extra*.8);
  a.telemetry=a.measure(air);return span;
 }
 int minutes(){int m=int(clock/60.);clock-=m*60.;return m;}
 static bool inside(planet::Geo g,double margin=0){auto p=planet::geoToAtlas(planet::Planet{},g);return p.x>=margin&&p.z>=margin&&p.x<=region::sideMetres()-margin&&p.z<=region::sideMetres()-margin;}
 static double floor(planet::Geo g){auto geo=planet::geography(g);return planet::aviation_global::renderHeight(g,geo);}
 // Rebase the same aircraft at each geographic step. Horizontal displacement
 // follows a great circle; velocity and the attitude basis are transported
 // along the sphere, preserving speed, pitch and bank across the poles.
 void enter(AircraftPhysics& a){location=planet::atlasToGeo(planet::Planet{},a.position.x,a.position.z,a.position.y);a.position.x=a.position.z=0;remote=true;parked=false;}
 void exit(AircraftPhysics& a){auto p=planet::geoToAtlas(planet::Planet{},location);a.position.x=p.x;a.position.z=p.z;remote=false;parked=false;}
 void rebase(AircraftPhysics& a,FlightAssist& hold){
  using namespace planet;double x=a.position.x,z=a.position.z,d=std::hypot(x,z);location.alt=a.position.y;if(d<1e-9){a.position.x=a.position.z=0;return;}
  auto old=frame(Planet{},location);auto tangent=(old.east*x+old.south*z)*(1/d);double angle=d/Planet{}.radius;
  auto newUp=old.up*std::cos(angle)+tangent*std::sin(angle);auto newTangent=tangent*std::cos(angle)-old.up*std::sin(angle);
  Geo next{std::atan2(newUp.y,std::hypot(newUp.x,newUp.z)),std::atan2(newUp.z,newUp.x),a.position.y};auto nf=frame(Planet{},next);
  auto move=[&](AirVector v){Vec w=old.east*v.x+old.up*v.y+old.south*v.z;w=w+newUp*dot(w,old.up)-old.up*dot(w,old.up)+newTangent*dot(w,tangent)-tangent*dot(w,tangent);return AirVector{dot(w,nf.east),dot(w,nf.up),dot(w,nf.south)};};
  a.velocity=move(a.velocity);a.forward=move(a.forward).unit();a.right=move(a.right).unit();a.up=move(a.up).unit();
  if(hold.active){auto h=move({std::sin(hold.heading),0,std::cos(hold.heading)});hold.heading=std::atan2(h.x,h.z);}
  location=next;a.position.x=a.position.z=0;
 }
};
}
