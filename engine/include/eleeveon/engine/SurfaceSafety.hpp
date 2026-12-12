#pragma once
#include "Terrain.hpp"
#include "RegionalPlan.hpp"
namespace eleeveon::engine {
inline bool landFootprint(Point2 p,float halfWidth,float halfDepth,const std::vector<Coast>& coasts){
 if(!std::isfinite(p.x)||!std::isfinite(p.z)||!std::isfinite(halfWidth)||!std::isfinite(halfDepth)||halfWidth<0||halfDepth<0)return false;
 // A conservative enclosing circle prevents a concave shoreline crossing the footprint.
 const float radius=std::hypot(halfWidth,halfDepth);
 for(const auto& c:coasts){if(!inside(p,c))continue;bool clear=true;for(size_t i=0;i<c.size();++i)if(segmentDistance(p,c[i],c[(i+1)%c.size()])<=radius){clear=false;break;}if(clear)return true;}return false;
}
inline bool validSavedPosition(Point2 p){return std::isfinite(p.x)&&std::isfinite(p.z)&&p.x>=45&&p.z>=45&&p.x<=region::sideAtlasUnits()-45&&p.z<=region::sideAtlasUnits()-45;}
}
