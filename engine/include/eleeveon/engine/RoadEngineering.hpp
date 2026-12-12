#pragma once
#include "RoadSurface.hpp"
namespace eleeveon::engine {
// Raise low sections to produce a grade-limited envelope without burying pavement.
inline void limitGrade(RoadSurface& r,float grade){
 for(size_t i=1;i<r.heights.size();++i){float d=(r.sections[i].distance-r.sections[i-1].distance)*Terrain::scale; r.heights[i]=std::max(r.heights[i],r.heights[i-1]-grade*d);}
 for(size_t i=r.heights.size();i>1;--i){float d=(r.sections[i-1].distance-r.sections[i-2].distance)*Terrain::scale;r.heights[i-2]=std::max(r.heights[i-2],r.heights[i-1]-grade*d);}
}
// Midpoint of upper and lower Lipschitz envelopes: permits cuts and fills.
inline void balanceGrade(RoadSurface& r,float grade){
 auto upper=r,lower=r; for(auto& h:lower.heights)h=-h;
 limitGrade(upper,grade);limitGrade(lower,grade);
 for(size_t i=0;i<r.heights.size();++i)r.heights[i]=(upper.heights[i]-lower.heights[i])*.5f;
}
// Side slope run in atlas units, using a 2:1 fill / 1:1 cut slope.
inline float roadEarthworkRun(float delta){return std::clamp(std::abs(delta)*(delta>=0?2.f:1.f)/Terrain::scale,20.f,120.f);}
inline float roadEarthworkWeight(float distance,float halfWidth,float delta){float u=std::clamp((distance-halfWidth)/roadEarthworkRun(delta),0.f,1.f);return 1.f-u*u*(3.f-2.f*u);}
inline bool guardrailBlocks(const RoadSurface& r,Point2 a,Point2 b,float feet){
 float y=r.sample(a);return std::isfinite(y)&&!std::isfinite(r.sample(b))&&std::abs(feet-y)<.8f;
}
// Shared support placement for rendering and collision. Atlas units are scaled to metres.
inline bool roadSupportAllowed(const std::vector<RoadSurface>& roads,size_t owner,size_t section,float base){
 const auto& r=roads[owner]; auto p=r.sections[section].center; float top=r.heights[section]-.5f;
 if(top<=base+2.f)return false;
 for(size_t k=0;k<roads.size();++k){if(k==owner)continue;const auto& other=roads[k];
 const float reach=other.width*.5f+25.f;bool blocked=false;
 other.visitSegments(p,p,reach,[&](size_t j){if(blocked)return;auto a=other.sections[j-1].center,b=other.sections[j].center;
 if(segmentDistance(p,a,b)>reach)return;
 if(std::min(other.heights[j-1],other.heights[j])<top+1.f && std::max(other.heights[j-1],other.heights[j])>base-1.f)blocked=true;
 });if(blocked)return false;
 }return true;
}
inline bool roadBarrierSegment(const RoadSurface& r,size_t i){return i>1 && i+1<r.sections.size();}
// Exact shared barrier edges; collision is evaluated at the crossing height.
inline bool barrierCrossing(const RoadSurface& r,Point2 a,Point2 b,float feet,float height){
 for(size_t i=1;i<r.sections.size();++i){if(!roadBarrierSegment(r,i))continue;
 for(float side:{-1.f,1.f}){auto c=roadEdge(r.sections[i-1],side*r.width/2),d=roadEdge(r.sections[i],side*r.width/2);
 float x=b.x-a.x,z=b.z-a.z,u=d.x-c.x,v=d.z-c.z,det=x*v-z*u;
 if(std::abs(det)<.0001f)continue;
 float t=((c.x-a.x)*v-(c.z-a.z)*u)/det,q=((c.x-a.x)*z-(c.z-a.z)*x)/det;
 if(t<0||t>1||q<0||q>1)continue;
 float y=r.heights[i-1]+q*(r.heights[i]-r.heights[i-1]);
 if(feet<y+1.33f && feet+height>y+.1f)return true;
 }}return false;
}
inline int signalPhase(double seconds){int t=int(std::fmod(std::max(0.0,seconds),64.0));return t<28?0:t<31?1:t<32?2:t<60?3:t<63?4:2;}
inline bool crossing(Point2 a,Point2 b,Point2 c,Point2 d,Point2& p){float x=b.x-a.x,z=b.z-a.z,u=d.x-c.x,v=d.z-c.z,det=x*v-z*u;if(std::abs(det)<.001f)return false;float s=((c.x-a.x)*v-(c.z-a.z)*u)/det,t=((c.x-a.x)*z-(c.z-a.z)*x)/det;if(s<0||s>1||t<0||t>1)return false;p={a.x+s*x,a.z+s*z};return true;}
}
