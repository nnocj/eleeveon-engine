#pragma once
#include "FacilityLayout.hpp"
#include "RegionalPlan.hpp"
#include "SurfaceSafety.hpp"
#include "WorldCoasts.hpp"
#include "SurfaceFlightView.hpp"
#include <array>
#include <cmath>
#include <optional>
namespace eleeveon::engine::space {
// All points supplied to this helper are in physical metres. Atlas collision
// queries use ten atlas units per metre, and are supplied by the caller.
inline bool terminalBuildingClear(double x,double z,double margin=2.){
 return std::abs(x-aerospaceTerminalX)>14.+margin||std::abs(z-aerospaceTerminalZ)>24.+margin;
}
inline bool localSurfaceInterface(planet::Vec q,bool surfaceMission,bool orbit,bool remote,bool failed){
 return surfaceMission&&!remote&&!failed&&surfaceFlightVisible(q,true,orbit);
}
template<class Walkable>
std::optional<region::Point> safeRecoveryExit(planet::Vec q,bool landed,bool failed,bool winged,double heading,Walkable walkable){
 if(!recoveryExitPosition(q,landed,failed)||!std::isfinite(heading))return std::nullopt;
 // Try the two sides of the vehicle first, then other headings. The parked
 // shuttle has a much larger footprint than a capsule. Never use its centre.
 const double first=winged?9.:4.;
 for(double distance:{first,first+3.,first+6.})for(double offset:{-planet::pi/2,planet::pi/2,planet::pi,0.,planet::pi/4,-planet::pi/4,3*planet::pi/4,-3*planet::pi/4}){
  const double angle=heading+offset;
  region::Point p{q.x+distance*std::sin(angle),q.z+distance*std::cos(angle)};
  if(!region::inTarget(p)||!terminalBuildingClear(p.x,p.z))continue;
  if(std::abs(p.x-q.x)<4.&&p.z>q.z&&p.z<q.z+12.)continue;
  Point2 atlas{float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z))};
  // Keep the player away from the shoreline, including in the extended map.
  if(!landFootprint(atlas,8.f,8.f,worldCoasts()))continue;
  if(walkable(atlas))return p;
 }
 return std::nullopt;
}
inline bool parkedInteraction(bool returning,bool landed,bool failed,bool remote){return returning&&landed&&!failed&&!remote;}
}
