#pragma once
#include "IntercontinentalPresentation.hpp"
#include "AircraftPhysics.hpp"
#include "CivilRunwayTrack.hpp"
#include <limits>
#include <cstring>
namespace eleeveon::engine {
// Advisory only. Distances in metres, velocities in m/s, bearings in radians.
struct CivilLandingGuidance {
 enum Stage { None, Prepare, Descend, Align, Final, Flare, Rollout, GoAround, Rejoin };
 Stage stage=None;
 const char* airport=""; double distance=0,thresholdDistance=0,runwayHeading=0,course=0,targetAltitude=0,targetSpeed=0,descentRate=0,targetThrottle=0,crosswind=0,runwayLength=0,topOfDescent=0; int cap=960,flaps=0;
 bool terrainCaution=false,weatherCaution=false;
 static constexpr double pi=planet::pi;
 static double bearing(planet::Geo a,planet::Geo b){return planet::chart::bearing(a,b)*pi/180.;}
 static double error(double a,double b){return std::abs(std::remainder(a-b,2*pi));}
 static double heading(const AircraftPhysics& a){return std::atan2(a.forward.x,-a.forward.z);}
 static bool intercontinentalLocal(double x,double z){
  auto distance=[&](double cx,double centre,double length){return std::hypot(x-cx,std::max(0.,std::abs(z-centre)-length*.5));};
  return distance(aerospaceRunwayX,aerospaceRunwayCenter,aerospaceRunwayLength)<distance(runwayX,runwayCenter,eleeveon::engine::runwayLength);
 }
 static AirVector localStart(bool intercontinental){return intercontinental?AirVector{aerospaceRunwayX,0,aerospaceRunwayNorth+60}:AirVector{runwayX,0,runwayNorth+50};}
 static double descentDistance(double altitude,double elevation,double speed){return std::max(0.,altitude-elevation-15.)*std::max(1./std::tan(3*pi/180.),std::max(25.,speed)/2.5)+2500.;}
 const char* label()const{switch(stage){case Prepare:return "PREPARE FOR DESCENT";case Descend:return "DESCENT";case Align:return "ALIGN WITH RUNWAY";case Final:return "FINAL APPROACH";case Flare:return "FLARE / TOUCHDOWN";case Rollout:return "RUNWAY ROLLOUT";case GoAround:return "UNSTABLE - GO AROUND";case Rejoin:return "REJOIN AIRPORT APPROACH";default:return "";}}
 static CivilLandingGuidance evaluate(const AircraftPhysics& a,planet::Geo here,AircraftAir air,double civilElevation=3.,double visibility=45000.,bool hazardous=false,bool landed=false,const char* trackedAirport=nullptr,int gpsAirport=-2,int gpsSide=0){
  using namespace planet; namespace ag=aviation_global;
  CivilLandingGuidance out; if(a.damaged||(a.grounded&&!landed))return out;
  auto t=a.measure(air);double track=t.groundSpeed>10?std::atan2(a.velocity.x,-a.velocity.z):heading(a);
  double best=std::numeric_limits<double>::infinity();
  auto consider=[&](const char* name,Geo centre,double length,double width){
   double range=std::min(450000.,std::max(12000.,1.35*descentDistance(a.position.y,centre.alt,t.groundSpeed)+8000.));
   const bool tracking=trackedAirport&&*trackedAirport;
   if(tracking&&std::strcmp(trackedAirport,name)!=0)return;
   if(!tracking&&std::abs(here.lat-centre.lat)>range/Planet{}.radius)return;
   double dist=global::distance(here,centre);if(!tracking&&dist>range)return;
   double to=bearing(here,centre);double toward=error(track,to);
   auto runwayFrame=frame(Planet{},centre);auto xy=runwayFrame.local(position(Planet{},{here.lat,here.lon,centre.alt}));
   bool overRunway=std::abs(xy.x)<width*.5+15.&&std::abs(xy.z)<length*.5+15.;
   const bool offApproach=dist>range||(toward>pi*.39&&!overRunway)||(overRunway&&t.verticalSpeed>1.&&a.position.y-centre.alt<150.);
   if(a.grounded){if(!overRunway||t.groundSpeed<5)return;}else if(!tracking&&offApproach)return;
   // Choose the reciprocal runway that is approached from the correct end;
   // headwind is a secondary preference, never a forced flight command.
   double chosen=0,score=1e30,td=0,align=0;Geo threshold{};
   for(double hd:{0.,pi}){
    if(gpsSide&&gpsAirport!=-2&&((gpsAirport==-1&&std::strcmp(name,"Averon Civil Airport")==0)||(gpsAirport>=0&&gpsAirport<ag::airportCount&&std::strcmp(name,ag::airports()[gpsAirport].name)==0))&&hd!=(gpsSide==1?0.:pi))continue;
    auto th=ag::advance(centre,hd+pi,std::max(50.,length*.5-80.));
    auto entry=ag::advance(th,hd+pi,5000.);
    double d=global::distance(here,th),entryD=global::distance(here,entry);
    double wind=air.wind.x*std::sin(hd)-air.wind.z*std::cos(hd);
    double v=overRunway?error(track,hd)*10000.:d+entryD*.45+error(track,hd)*350.+std::max(0.,wind)*120.;
    if(v<score){score=v;chosen=hd;td=d;threshold=th;align=error(bearing(here,th),hd);}
   }
   double rank=dist+3500.*toward+1000.*align;if(rank>=best)return;
   if(overRunway){td=0;align=0;}
   CivilLandingGuidance g;g.airport=name;g.distance=dist;g.thresholdDistance=td;g.runwayHeading=chosen;g.runwayLength=length;
   g.topOfDescent=descentDistance(a.position.y,centre.alt,t.groundSpeed);
   double agl=a.position.y-centre.alt; double safeCl=a.spec.zeroLift+.45+ a.spec.liftSlope*a.spec.stallAngle*.72;
   double density=std::max(.2,planet::density(Planet{},centre.alt));
   double stall=std::sqrt(2*a.spec.mass*space::zevotuGravity/(density*a.spec.wingArea*safeCl));
   g.targetSpeed=std::clamp(stall*1.30,30.,52.);g.flaps=2;
   g.targetAltitude=centre.alt+std::max(1.2,td*std::tan(3*pi/180.));
   g.descentRate=std::clamp(-std::max(0.,a.position.y-g.targetAltitude)/std::max(15.,td/std::max(t.groundSpeed,20.)),-3.5,0.);
   g.crosswind=std::abs(air.wind.x*std::cos(chosen)+air.wind.z*std::sin(chosen));
   g.weatherCaution=hazardous||visibility<1500.||g.crosswind>10.;
   g.terrainCaution=air.groundHeight+80>g.targetAltitude&&td>1600.;
   auto entry=ag::advance(threshold,chosen+pi,5000.);
   g.course=(td>3500&&align>.25)?bearing(here,entry):bearing(here,threshold);
   if(a.grounded){auto f=frame(Planet{},centre);auto q=f.local(position(Planet{},{here.lat,here.lon,centre.alt}));if(std::abs(q.x)>width*.5||std::abs(q.z)>length*.5||error(track,chosen)>.5)return;g.stage=Rollout;g.cap=1;g.targetThrottle=0;g.targetSpeed=0;}
   else if(td<1600){g.stage=Final;g.cap=1;g.course=chosen;bool unstable=align>.30||error(track,chosen)>.35||agl>td*.10+35||t.airspeed>g.targetSpeed*1.55||t.airspeed<stall*1.05||t.verticalSpeed< -5.||g.weatherCaution||t.stalled;if(unstable)g.stage=GoAround;else if(agl<12&&td<220)g.stage=Flare;}
   else if(td<6500){g.stage=Align;g.cap=8;g.targetSpeed=std::max(g.targetSpeed*1.2,38.);g.flaps=1;}
   else if(td<=g.topOfDescent){g.stage=Descend;g.cap=64;g.targetSpeed=std::max(g.targetSpeed*1.4,45.);g.flaps=0;}
   else {g.stage=Prepare;g.cap=64;g.targetSpeed=std::max(g.targetSpeed*1.5,48.);g.targetAltitude=std::max(g.targetAltitude,a.position.y);g.flaps=0;}
   if(!a.grounded){double equilibrium=t.drag/std::max(1.,a.spec.thrust);g.targetThrottle=std::clamp(equilibrium+(g.targetSpeed-t.airspeed)*.035+g.descentRate*.055,.12,.85);if(g.stage==GoAround){g.targetThrottle=1.;g.descentRate=3.;g.targetAltitude=centre.alt+500.;g.flaps=1;}if(g.stage==Flare){g.targetThrottle=0.;g.descentRate=-.5;}}
   if(!a.grounded&&tracking&&offApproach){g.stage=Rejoin;g.cap=960;g.course=bearing(here,entry);g.targetAltitude=std::max(a.position.y,air.groundHeight+500.);g.descentRate=0.;g.targetThrottle=std::clamp(t.drag/std::max(1.,a.spec.thrust),.12,.85);g.targetSpeed=std::max(t.airspeed,45.);g.flaps=0;}
   if(g.terrainCaution){g.targetAltitude=std::max(g.targetAltitude,air.groundHeight+100);g.descentRate=std::max(0.,g.descentRate);}
   best=rank;out=g;
  };
  for(auto ap:ag::airports())consider(ap.name,ap.location,ap.runway,ap.sharedUse?aerospaceRunwayWidth:infrastructure::runwayWidth);
  consider("Averon Civil Airport",atlasToGeo(Planet{},runwayX,runwayCenter,civilElevation),eleeveon::engine::runwayLength,runwayWidth);
  return out;
 }
 // Screen the next part of the planned approach using the same terrain source as
 // the flight scene. This is a sampled caution, not a certified obstacle database.
 template<class Floor> void screenTerrain(planet::Geo here,const AircraftPhysics& a,Floor floor){
  if(stage==None||stage==Rollout||stage==Flare||stage==GoAround)return;
  const double look=std::min(12000.,std::max(0.,thresholdDistance-300.));
  if(look<300.)return;
  for(int i=1;i<=4;++i){double d=look*i/4.;auto q=planet::aviation_global::advance(here,course,d);double predicted=a.position.y+(targetAltitude-a.position.y)*std::min(1.,d/std::max(look,thresholdDistance));double surface=floor(q);double margin=std::clamp((thresholdDistance-d)*.035,12.,100.);if(surface+margin>predicted){terrainCaution=true;targetAltitude=std::max(targetAltitude,surface+margin+30.);descentRate=std::max(0.,descentRate);}}
 }
};
}
