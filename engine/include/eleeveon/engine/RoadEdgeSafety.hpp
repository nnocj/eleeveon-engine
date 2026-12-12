#pragma once
#include "RoadEngineering.hpp"
namespace eleeveon::engine {
// Ground roads need protection only where the natural shoulder drops away.
inline bool hazardousRoadEdge(const RoadSurface& r,const Terrain& terrain,size_t i,float side){
 if(!roadBarrierSegment(r,i)||i>=r.heights.size())return false;
 for(size_t j:{i-1,i}){auto p=roadEdge(r.sections[j],side*(r.width*.5f+25.f));if(r.heights[j]-terrain.naturalHeight(p)>2.5f)return true;}
 return false;
}
inline bool roadEdgeJunction(const std::vector<RoadSurface>& roads,size_t owner,size_t i){
 const auto& r=roads[owner]; auto a=r.sections[i-1].center,b=r.sections[i].center;
 Point2 mid{(a.x+b.x)*.5f,(a.z+b.z)*.5f}; float y=(r.heights[i-1]+r.heights[i])*.5f;
 for(size_t k=0;k<roads.size();++k){if(k==owner)continue;const auto& o=roads[k];
 for(size_t j=1;j<o.sections.size();++j){if(std::abs(y-(o.heights[j-1]+o.heights[j])*.5f)>=.65f)continue;
 if(segmentDistance(mid,o.sections[j-1].center,o.sections[j].center)<=(r.width+o.width)*.5f+20.f+std::hypot(a.x-b.x,a.z-b.z)*.5f)return true;}}
 return false;
}
inline bool hazardousEdgeCrossing(const RoadSurface& r,const Terrain& terrain,Point2 a,Point2 b,float feet,float height,const std::vector<RoadSurface>* roads=nullptr,size_t owner=0){
 bool blocked=false; r.visitSegments(a,b,r.width+40.f,[&](size_t i){if(blocked)return;for(float side:{-1.f,1.f}){
 auto c=roadEdge(r.sections[i-1],side*r.width*.5f),d=roadEdge(r.sections[i],side*r.width*.5f);Point2 p;
 if(!crossing(a,b,c,d,p))continue;
 if(!hazardousRoadEdge(r,terrain,i,side)||(roads&&roadEdgeJunction(*roads,owner,i)))continue;
 float len=std::hypot(d.x-c.x,d.z-c.z);if(len<.001f)continue;
 float u=std::clamp(std::hypot(p.x-c.x,p.z-c.z)/len,0.f,1.f);float y=r.heights[i-1]+u*(r.heights[i]-r.heights[i-1]);
 if(feet<y+1.33f&&feet+height>y+.1f){blocked=true;return;}
 }});return blocked;
}
}
