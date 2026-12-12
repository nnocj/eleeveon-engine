#pragma once
#include "RecoveryTerrain.hpp"
#include "RoadSurface.hpp"
#include <vector>
namespace eleeveon::engine::space {
// Dedicated oversized-vehicle corridor. The receiving bay is on the East
// Coastal island; the original inland launch complex is still a separate leg.
inline constexpr char inlandTransportRoadId[]="aerospace-heavy-transfer";
inline constexpr double inlandStraight=25.,inlandRadius=25.,inlandArc=inlandRadius*planet::pi/2.;
inline constexpr double inlandReceivingX=5150.,inlandReceivingZ=aerospaceStagingZ+inlandStraight+inlandRadius;
inline constexpr double inlandLength=inlandStraight+inlandArc+(aerospaceStagingX-inlandRadius-inlandReceivingX);
inline constexpr double inlandBridgeStart=20.,inlandDeckEnd=inlandLength+15.,inlandWidth=24.;
struct InlandPose {double x,z,heading;};
inline InlandPose inlandPose(double distance){
 double d=std::clamp(distance,-15.,inlandDeckEnd);
 if(d<=inlandStraight)return {aerospaceStagingX,aerospaceStagingZ+d,0.};
 if(d<inlandStraight+inlandArc){double a=(d-inlandStraight)/inlandRadius;return {aerospaceStagingX-inlandRadius*(1-std::cos(a)),aerospaceStagingZ+inlandStraight+inlandRadius*std::sin(a),-a};}
 return {aerospaceStagingX-inlandRadius-(d-inlandStraight-inlandArc),inlandReceivingZ,-planet::pi/2};
}
inline double inlandDeck(double distance){
 const double d=std::clamp(distance,0.,inlandDeckEnd);
 static const double endHeight=recoveryGround(inlandPose(inlandDeckEnd).x,inlandReceivingZ)+.25;
 // 8% approach, high deck over the coastal ridge, 7% departure. No discontinuous
 // snap at the staging handoff. Heights are shared with the rendered road.
 return std::min({15.,3.+.08*std::max(0.,d-inlandBridgeStart),endHeight+.07*(inlandDeckEnd-d)});
}
inline Point2 inlandAtlas(InlandPose p){return {float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z))};}
inline std::vector<Point2> inlandRoadPath(){
 std::vector<Point2> out;
 for(double d=inlandBridgeStart;d<inlandDeckEnd;d+=2.)out.push_back(inlandAtlas(inlandPose(d)));
 out.push_back(inlandAtlas(inlandPose(inlandDeckEnd)));return out;
}
inline RoadSurface inlandRoadSurface(){
 RoadSurface road;road.sections=roadSections(inlandRoadPath());road.width=float(inlandWidth/region::metresPerAtlasUnit);road.serviceOnly=true;
 const double length=road.sections.back().distance;
 for(const auto& s:road.sections)road.heights.push_back(float(inlandDeck(inlandBridgeStart+(inlandDeckEnd-inlandBridgeStart)*s.distance/length)));
 road.buildBlocks();return road;
}
// Validate the winged vehicle and tug footprint against the actual shared deck.
// The first metres remain on the pre-existing paved staging strip.
inline bool inlandFootprint(double d){
 static const auto path=inlandRoadPath();
 auto p=inlandPose(d);
 for(double side:{-5.5,0.,5.5})for(double end:{-7.,0.,9.}){
  double x=p.x+side*std::cos(p.heading)+end*std::sin(p.heading),z=p.z-side*std::sin(p.heading)+end*std::cos(p.heading);
  if(!region::inTarget({x,z}))return false;
  if(d<inlandBridgeStart+8.&&std::abs(x-aerospaceStagingX)<=7.5&&z>=aerospaceStagingZ-15.&&z<=aerospaceStagingZ+inlandBridgeStart+8.)continue;
  auto q=inlandAtlas({x,z,0.});
  bool supported=false;for(std::size_t i=1;i<path.size();++i)if(segmentDistance(q,path[i-1],path[i])<=(inlandWidth/2.-1.)/region::metresPerAtlasUnit){supported=true;break;}if(!supported)return false;
 }
 return true;
}
}
