#pragma once
#include "RecoveryDestination.hpp"
#include "WatercraftPhysics.hpp"
#include "StageRecovery.hpp"
#include <array>
namespace eleeveon::engine::space {
// Metres, in the same local chart used by the flight recovery controller.
// Rescue berth lies on the south side of the mainland ferry pier; do not
// occupy the ferry's normal berth. The existing pier is the shore handoff.
inline constexpr region::Point rescueBerth{1575.,1664.};
inline constexpr region::Point rescueDeparture{1575.,1678.};
inline double marineDistance(region::Point a,region::Point b){return std::hypot(a.x-b.x,a.z-b.z);}
inline Point2 marineAtlas(region::Point p){return {float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z))};}
inline double ferryLaneDistance(region::Point p){auto q=marineAtlas(p);double best=1e30;for(size_t i=1;i<resortFerryPath.size();++i)best=std::min(best,double(segmentDistance(q,resortFerryPath[i-1],resortFerryPath[i])*Terrain::scale));return best;}
inline bool rescueFerryClear(region::Point current,region::Point next,double time){
 // Reserve a crossing while outside the lane. Do not stop a crossing
 // halfway through simply because the ferry is approaching its own lane.
 constexpr double lane=16.;
 if(ferryLaneDistance(current)>=lane&&ferryLaneDistance(next)<lane){
  for(int i=0;i<=30;++i){auto f=resortFerryPose(float(time+i*.5));auto q=marineAtlas(next);if(std::hypot(q.x-f.p.x,q.z-f.p.z)*Terrain::scale<75.)return false;}
 }
 auto f=resortFerryPose(float(time));auto q=marineAtlas(next);
 return ferryLaneDistance(current)<lane||std::hypot(q.x-f.p.x,q.z-f.p.z)*Terrain::scale>14.;
}
inline bool rescueWater(region::Point p){return vesselClear(marineAtlas(p),4.5f,worldCoasts());}
inline bool rescueSegment(region::Point a,region::Point b){
 if(!std::isfinite(marineDistance(a,b)))return false;
 int n=std::max(1,int(std::ceil(marineDistance(a,b)/2.)));
 for(int i=0;i<=n;++i){double t=double(i)/n;if(!rescueWater({a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t}))return false;}return true;
}
struct MarineRecovery {
 enum Phase { Idle, Outbound, Pickup, Inbound, Docked, WalkingPier, Complete, Blocked } phase=Idle;
 region::Point capsule{},boat{};
 std::array<region::Point,4> path{};
 int leg=0; double heading=0,speed=0,pickupTime=0,walkTime=0; bool trafficHold=false;
 bool aboard()const{return phase==Inbound||phase==Docked||phase==WalkingPier;}
 bool visible()const{return phase!=Idle&&phase!=Blocked;}
 bool ready()const{return phase==Docked;}
 region::Point pierPoint()const{auto p=dockEnd(0);return {region::atlasToMetres(p.x),region::atlasToMetres(p.z)};}
 region::Point gangwayStart()const{return {boat.x,boat.z-1.5};}
 double walkProgress()const{return std::clamp(walkTime/8.,0.,1.);}
 region::Point passengerPosition()const{if(phase!=WalkingPier&&phase!=Complete)return boat;auto a=gangwayStart(),b=pierPoint();double t=walkProgress();return {a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t};}
 bool begin(region::Point c){
  if(phase!=Idle)return false;
  capsule=c;
  if(!region::inTarget(c)||!std::isfinite(c.x)||!std::isfinite(c.z)||recoveryLand(c.x,c.z)||marineDistance(c,{capsuleOceanZone.x,capsuleOceanZone.z})>capsuleOceanZone.radius+.1){phase=Blocked;return false;}
  // Approach from the pier side when possible, without crossing the capsule.
  const double a=std::atan2(rescueDeparture.x-c.x,rescueDeparture.z-c.z);
  for(int i=0;i<8;++i){double angle=a+(i==0?0:(i%2?1:-1)*((i+1)/2)*planet::pi/4.);region::Point pickup{c.x+5.5*std::sin(angle),c.z+5.5*std::cos(angle)};
   if(ferryLaneDistance(pickup)<16.||!rescueSegment(rescueBerth,rescueDeparture)||!rescueSegment(rescueDeparture,pickup))continue;
   path={rescueBerth,rescueDeparture,pickup,pickup};boat=rescueBerth;heading=0;phase=Outbound;leg=1;return true;}
  phase=Blocked;return false;
 }
 template<class Clear>void update(double dt,Clear clear){
  if(!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.25);trafficHold=false;
  if(phase==WalkingPier){walkTime=std::min(8.,walkTime+dt);if(walkTime>=8.)phase=Complete;return;}
  if(phase==Pickup){if(!clear(boat)){trafficHold=true;return;}pickupTime+=dt;if(pickupTime>=6.){phase=Inbound;leg=1;speed=0;}return;}
  if(phase!=Outbound&&phase!=Inbound)return;
  auto target=path[leg];double d=marineDistance(boat,target);
  if(d<1e-7){speed=0;if(phase==Outbound){if(leg==2){phase=Pickup;pickupTime=0;}else ++leg;}else{if(leg==0)phase=Docked;else --leg;}return;}
  // Decelerate to each waypoint and never advance past it. The same route
  // is traversed in reverse with the passenger aboard.
  const double wanted=std::min(7.,std::sqrt(2.*1.8*d));
  double nextSpeed=speed+std::clamp(wanted-speed,-1.8*dt,1.5*dt);
  double travel=std::min(d,nextSpeed*dt);
  region::Point next{boat.x+(target.x-boat.x)*travel/d,boat.z+(target.z-boat.z)*travel/d};
  if(!rescueWater(next)||!clear(next)){speed=0;trafficHold=true;return;}
  heading=std::atan2(target.x-boat.x,target.z-boat.z);boat=next;speed=nextSpeed;
 }
 bool disembark(){if(!ready())return false;phase=WalkingPier;walkTime=0;return true;}
 const char* status()const{if(trafficHold)return "Marine recovery: waiting for clear water";switch(phase){case Outbound:return "Rescue boat approaching capsule";case Pickup:return "Marine crew transferring passenger";case Inbound:return "Rescue boat returning to pier";case Docked:return "Rescue boat docked - E to disembark";case Blocked:return "Marine recovery unavailable: no safe water route";case WalkingPier:return "Walking across rescue gangway";case Complete:return "Marine recovery complete";default:return "Awaiting marine recovery";}}
};
struct RecoveredBoosterPose {
 bool valid=false,tower=false; double x=0,y=0,z=0,arms=0;
};
inline RecoveredBoosterPose recoveredBoosterPose(planet::Planet body,const StageRecovery& booster,double separationTime){
 if(booster.state!=StageRecovery::Landed&&booster.state!=StageRecovery::Captured)return {};
 // The booster has its own clock, independent of subsequent crew mission time.
 auto q=surfaceFlightPosition(body,booster.p,separationTime+booster.elapsed);
 return {region::inTarget({q.x,q.z})&&std::isfinite(q.y),booster.state==StageRecovery::Captured,q.x,q.y,q.z,booster.arms};
}
}
