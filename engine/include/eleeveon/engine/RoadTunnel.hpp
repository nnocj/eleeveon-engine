#pragma once
#include "RoadRetaining.hpp"
namespace eleeveon::engine {
// Covered cut-and-cover sections use the existing graded road excavation.
inline bool coveredRoadSection(const RoadSurface& r,const Terrain& natural,size_t i){
 if(i==0||i>=r.sections.size()||i>=r.heights.size())return false;
 if(r.subsea && r.heights[i-1]<=-7.5f && r.heights[i]<=-7.5f)return true;
 for(size_t j:{i-1,i})for(float side:{-1.f,0.f,1.f})
  if(natural.naturalHeight(roadEdge(r.sections[j],side*(r.width*.5f+5.f)))-r.heights[j]<7.5f)return false;
 return true;
}
inline bool tunnelWallCrossing(const RoadSurface& r,const Terrain& natural,Point2 a,Point2 b,float feet,float height){
 bool blocked=false; r.visitSegments(a,b,r.width+40.f,[&](size_t i){if(blocked)return;for(float side:{-1.f,1.f}){
 auto c=roadEdge(r.sections[i-1],side*(r.width*.5f+5.f)),d=roadEdge(r.sections[i],side*(r.width*.5f+5.f));Point2 p;
 if(!crossing(a,b,c,d,p)||!coveredRoadSection(r,natural,i))continue;
 float len=std::hypot(d.x-c.x,d.z-c.z);if(len<.001f)continue;
 float u=std::clamp(std::hypot(p.x-c.x,p.z-c.z)/len,0.f,1.f),y=r.heights[i-1]+u*(r.heights[i]-r.heights[i-1]);
 if(feet<y+5.5f&&feet+height>y){blocked=true;return;}
 }});return blocked;
}
// Roof underside at the projected road elevation; reject points outside the bore.
inline float tunnelCeiling(const RoadSurface& r,const Terrain& natural,Point2 p,float feet){
 float result=std::numeric_limits<float>::infinity();
 r.visitSegments(p,p,r.width*.5f+5.f,[&](size_t i){
 if(i>=r.heights.size())return;
 auto a=r.sections[i-1].center,b=r.sections[i].center;
 float x=b.x-a.x,z=b.z-a.z,l=x*x+z*z;if(l<=0)return;
 float u=((p.x-a.x)*x+(p.z-a.z)*z)/l;
 if(u<0||u>1||std::hypot(p.x-a.x-u*x,p.z-a.z-u*z)>r.width*.5f+5.f)return;
 float roof=r.heights[i-1]+u*(r.heights[i]-r.heights[i-1])+5.5f;
 if(roof>feet+.05f&&roof<result&&coveredRoadSection(r,natural,i))result=roof;
 });return result;
}
inline bool tunnelPortal(const RoadSurface& r,const Terrain& t,size_t i,bool end){
 if(!coveredRoadSection(r,t,i))return false;
 return end ? !coveredRoadSection(r,t,i+1) : !coveredRoadSection(r,t,i-1);
}
}
