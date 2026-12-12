#pragma once
#include "RoadSurface.hpp"
namespace eleeveon::engine {
inline bool preserveSubseaCover(float naturalHeight,float roadFloor){return naturalHeight-roadFloor>7.5f;}
inline void subseaProfile(RoadSurface& r){
 if(r.sections.size()<2 || r.sections.size()!=r.heights.size())return;
 r.subsea=true;
 const float start=r.heights.front(),end=r.heights.back(),total=r.sections.back().distance*Terrain::scale;
 // Smooth ramps sized by elevation change, with no overlap on short routes.
 if(total<=0.f)return;
 const float descent=std::max(320.f,1.5f*std::abs(start+13.f)/.075f);
 const float ascent=std::max(320.f,1.5f*std::abs(end+13.f)/.075f);
 const float factor=std::min(1.f,total/(descent+ascent));
 const float left=descent*factor,right=ascent*factor;
 // If there is insufficient length, retain endpoint continuity and reduce depth.
 const float bottom=factor>=1.f ? -13.f : std::max(-13.f,std::max(start-.05f*left,end-.05f*right));
 // When endpoint elevation alone exceeds the ramp budget, use a monotone connection.
 if(bottom>std::min(start,end)){for(size_t i=0;i<r.sections.size();++i){float u=r.sections[i].distance*Terrain::scale/total;r.heights[i]=start+(end-start)*u;}r.heights.back()=end;return;}
 for(size_t i=0;i<r.sections.size();++i){float d=r.sections[i].distance*Terrain::scale;
 float u=std::clamp(d/left,0.f,1.f),v=std::clamp((total-d)/right,0.f,1.f);
 u=u*u*(3-2*u);v=v*v*(3-2*v);
 r.heights[i]=bottom+(start-bottom)*(1-u)+(end-bottom)*(1-v);}
 r.heights.front()=start;r.heights.back()=end;
}
// Use the same lateral envelope as the tunnel walls, including the shoulder.
inline float subseaFloor(const RoadSurface& r,Point2 p){
 if(!r.subsea || r.sections.size()!=r.heights.size())return -std::numeric_limits<float>::infinity();
 return r.sampleWithin(p,r.width*.5f+5.f);
}
inline bool dryRoadBore(const RoadSurface& r,Point2 p,float feet){
 if(!r.subsea || r.sections.size()!=r.heights.size())return false;
 float y=subseaFloor(r,p);return std::isfinite(y)&&feet>=y-.8f&&feet<y+5.5f;
}
}
