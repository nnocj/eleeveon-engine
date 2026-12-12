#pragma once
#include "RoadEngineering.hpp"
#include "RoadEdgeSafety.hpp"
namespace eleeveon::engine {
struct RetainingFace { Point2 a,b; float topA,topB,baseA,baseB; };
// Fill-side walls beneath the shoulder, never across the carriageway.
inline bool retainingFace(const RoadSurface& r,const Terrain& terrain,size_t i,float side,RetainingFace& out){
 if(i==0||i>=r.sections.size()||i>=r.heights.size())return false;
 float offset=side*(r.width*.5f+20.f);
 auto a=roadEdge(r.sections[i-1],offset),b=roadEdge(r.sections[i],offset);
 float ta=r.heights[i-1],tb=r.heights[i];
 float ba=terrain.height(a),bb=terrain.height(b);
 if(!std::isfinite(ba)||!std::isfinite(bb)||std::min(ta-ba,tb-bb)<1.5f||std::max(ta-ba,tb-bb)>8.f)return false;
 out={a,b,ta,tb,ba,bb};return true;
}
// A tunnel candidate requires sustained cover; this does not excavate terrain.
inline bool tunnelCandidate(const RoadSurface& r,const Terrain& terrain,size_t first,size_t last,float clearance=5.5f){
 if(first>=last||last>=r.sections.size()||last>=r.heights.size()||clearance<=0)return false;
 if((r.sections[last].distance-r.sections[first].distance)*Terrain::scale<30.f)return false;
 for(size_t i=first;i<=last;++i)for(float side:{-1.f,0.f,1.f})
 if(terrain.naturalHeight(roadEdge(r.sections[i],side*r.width*.5f))-r.heights[i]<clearance+2.f)return false;
 return true;
}
}
namespace eleeveon::engine {
// Match the rendered wall and interpolate its vertical extent at the crossing.
inline bool retainingCrossing(const RoadSurface& r,const Terrain& t,Point2 a,Point2 b,float feet,float height,const std::vector<RoadSurface>& roads,size_t owner){
 bool blocked=false; r.visitSegments(a,b,r.width+40.f,[&](size_t i){if(blocked)return;for(float side:{-1.f,1.f}){
 Point2 p;
 auto c=roadEdge(r.sections[i-1],side*(r.width*.5f+20.f)),d=roadEdge(r.sections[i],side*(r.width*.5f+20.f));
 if(!crossing(a,b,c,d,p))continue;
 RetainingFace f;
 if(!retainingFace(r,t,i,side,f))continue;
 if(roadEdgeJunction(roads,owner,i))continue;
 float len=std::hypot(f.b.x-f.a.x,f.b.z-f.a.z);if(len<.001f)continue;
 float u=std::clamp(std::hypot(p.x-f.a.x,p.z-f.a.z)/len,0.f,1.f);
 if(feet<f.topA+u*(f.topB-f.topA)&&feet+height>f.baseA+u*(f.baseB-f.baseA)){blocked=true;return;}
 }});return blocked;
}
}
