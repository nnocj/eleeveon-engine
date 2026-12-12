#pragma once
#include "IntercontinentalFlight.hpp"
#include "GlobalNavigation.hpp"
namespace eleeveon::engine {
// A runway route is an advisory GPS path, not an autopilot command. All points
// are expressed in the same geographic chart as the rendered runway pavement.
struct CivilRunwayTrack {
 using Geo=planet::Geo;
 struct Path {
  bool valid=false,final=false,complete=false,missed=false;
  Geo gate{},threshold{},touchdown{},next{};
  const char* airport=""; double heading=0,remaining=0,legDistance=0;
  const char* leg()const{return complete?"RUNWAY REACHED":missed?"MISSED TOUCHDOWN - REJOIN":final?"TOUCHDOWN":"RUNWAY ENTRY";}
 };
 int selected=-2,side=0; // -1 = local civil runway; 0..5 = intercontinental
 bool joined=false,finished=false,missed=false;
 static constexpr double approachLength=5000.;
 void clear(){*this={};}
 static int identify(const planet::chart::Waypoint& target){
  if(!target.marked)return -2;
  using namespace planet;auto key=chart::folded(target.name);
  if(key=="averon civil airport")return -1;
  auto list=aviation_global::airports();for(int i=0;i<int(list.size());++i){auto a=list[i];if(key==chart::folded(a.name)||key==chart::folded(a.code)||(i==0&&(key=="averon intercontinental airport"||key=="averon intercontinental boarding")))return i;}
  return -2;
 }
 static Geo point(int airport,int side,double fromThreshold,double civilElevation=3.){
  using namespace planet;namespace ag=aviation_global;
  if(airport==-1)return atlasToGeo(Planet{},runwayX,runwayCenter+side*(runwayLength*.5-fromThreshold),civilElevation);
  const auto ap=ag::airports()[airport];double z=side*(ap.runway*.5-fromThreshold);
  if(airport==0)return atlasToGeo(Planet{},aerospaceRunwayX,aerospaceRunwayCenter+z,aerospaceRunwayElevation);
  return infrastructure::at(infrastructure::sites[airport-1],infrastructure::runwayX,z);
 }
 Path update(const planet::chart::Waypoint& target,Geo here,double track,double civilElevation=3.,bool grounded=false){
  using namespace planet;namespace ag=aviation_global;
  const int id=identify(target);if(id==-2){clear();return {};}
  auto ap=ag::airports();double length=id==-1?runwayLength:ap[id].runway;
  double width=id==-1?runwayWidth:id==0?aerospaceRunwayWidth:infrastructure::runwayWidth;
  const double offset=std::min(350.,length*.15);
  if(id!=selected){clear();selected=id;}
  // Choose the closer entry end, using heading as a tie-breaker. Keep that end
  // for the whole approach to prevent the route swapping ends during turns.
  if(!side){double best=1e100;for(int s:{-1,1}){auto gate=point(id,s,-approachLength,civilElevation);auto th=point(id,s,0,civilElevation);double h=chart::bearing(gate,th)*deg;double score=global::distance(here,gate)+350.*std::abs(std::remainder(track-h,2*pi));if(score<best){best=score;side=s;}}}
  Path out;out.valid=true;out.airport=id==-1?"Averon Civil Airport":ap[id].name;
  out.gate=point(id,side,-approachLength,civilElevation);out.threshold=point(id,side,0,civilElevation);out.touchdown=point(id,side,offset,civilElevation);
  out.heading=chart::bearing(out.threshold,out.touchdown)*deg;
  auto f=frame(Planet{},out.threshold);auto p=f.local(position(Planet{},{here.lat,here.lon,out.threshold.alt}));
  const double along=-side*p.z, cross=std::abs(p.x), align=std::abs(std::remainder(track-out.heading,2*pi));
  const double gateDistance=global::distance(here,out.gate);
  // Join only if on the inbound side and close to the extended centreline;
  // don't shortcut across the runway from a lateral position.
  if(!joined&&((gateDistance<80.&&cross<40.)||(along>=-approachLength-150.&&along<=offset&&cross<std::max(20.,std::min(130.,-along*.025))&&align<.40))){joined=true;missed=false;}
  if(joined&&!grounded&&(cross>std::max(180.,std::min(600.,-along*.10))||along>length+500.))joined=false;
  if(joined&&grounded&&along>=-10.&&along<=length+10.&&cross<=width*.5)finished=true;
  out.complete=finished;
  if(joined&&!grounded&&along>offset+200.){joined=false;missed=true;}
  out.missed=missed&&!finished;
  out.final=joined;out.next=joined?out.touchdown:out.gate;
  out.legDistance=global::distance(here,out.next);
  out.remaining=out.complete?0.:out.legDistance+(joined?0.:global::distance(out.gate,out.touchdown));
  return out;
 }
};
}
