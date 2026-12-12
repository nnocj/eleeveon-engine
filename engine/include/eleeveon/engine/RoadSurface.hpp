#pragma once
#include "RoadGeometry.hpp"
#include <limits>
namespace eleeveon::engine {
struct RoadSurface {
 std::vector<RoadSection> sections; std::vector<float> heights; float width=0; bool subsea=false;
 struct Block {size_t first,last;float x0,z0,x1,z1;};
 std::vector<Block> blocks;
 Block bounds{};
 bool serviceOnly=false; // excluded from ordinary autonomous traffic, still drivable
 bool overlaps(Point2 a,Point2 b,float pad) const {
  if(sections.empty())return false;
  if(blocks.empty())return true; // unindexed geometry: conservative fallback
  return std::max(a.x,b.x)>=bounds.x0-pad&&std::min(a.x,b.x)<=bounds.x1+pad&&std::max(a.z,b.z)>=bounds.z0-pad&&std::min(a.z,b.z)<=bounds.z1+pad;
 }
 // Build only after geometry is finalized. Heights can change without invalidating bounds.
 void buildBlocks(){blocks.clear();for(size_t first=1;first<sections.size();first+=32){size_t last=std::min(first+32,sections.size());auto p=sections[first-1].center;Block b{first,last,p.x,p.z,p.x,p.z};for(size_t i=first;i<last;++i){auto q=sections[i].center;b.x0=std::min(b.x0,q.x);b.x1=std::max(b.x1,q.x);b.z0=std::min(b.z0,q.z);b.z1=std::max(b.z1,q.z);}blocks.push_back(b);if(blocks.size()==1)bounds=b;else{bounds.x0=std::min(bounds.x0,b.x0);bounds.z0=std::min(bounds.z0,b.z0);bounds.x1=std::max(bounds.x1,b.x1);bounds.z1=std::max(bounds.z1,b.z1);}}}
 template<class F> void visitSegments(Point2 a,Point2 b,float pad,F visit) const {
  if(!overlaps(a,b,pad))return;
  if(blocks.empty()){for(size_t i=1;i<sections.size();++i)visit(i);return;}
  for(const auto& q:blocks){if(std::max(a.x,b.x)<q.x0-pad||std::min(a.x,b.x)>q.x1+pad||std::max(a.z,b.z)<q.z0-pad||std::min(a.z,b.z)>q.z1+pad)continue;for(size_t i=q.first;i<q.last;++i)visit(i);}
 }
 float sample(Point2 p) const {return sampleWithin(p,width/2);}
 float sampleWithin(Point2 p,float radius) const {
  float best=radius*radius, result=-std::numeric_limits<float>::infinity();
  visitSegments(p,p,radius,[&](size_t i){auto a=sections[i-1].center,b=sections[i].center;if(p.x<std::min(a.x,b.x)-radius||p.x>std::max(a.x,b.x)+radius||p.z<std::min(a.z,b.z)-radius||p.z>std::max(a.z,b.z)+radius)return;float x=b.x-a.x,z=b.z-a.z,l=x*x+z*z;if(l<=0)return;float u=((p.x-a.x)*x+(p.z-a.z)*z)/l;if(u<0||u>1)return;float dx=p.x-a.x-u*x,dz=p.z-a.z-u*z,d=dx*dx+dz*dz;if(d<=best){best=d;result=heights[i-1]+u*(heights[i]-heights[i-1]);}});
  return result;
 }
};
inline RoadSurface makeRoadSurface(const Terrain& t,const std::vector<Point2>& path,float width,bool elevated){
 RoadSurface r; r.sections=roadSections(path);r.width=width;if(r.sections.empty())return r;
 float total=r.sections.back().distance;
 const bool deck=elevated&&total>0;const float start=deck?t.height(path.front()):0.f,end=deck?t.height(path.back()):0.f;
 r.heights.reserve(r.sections.size());for(auto s:r.sections){float h;if(deck){float u=s.distance/total;h=(1-u)*start+u*end+.45f+6*std::min(1.f,std::min(u,1-u)*8);}else h=t.height(s.center)+.45f;r.heights.push_back(h); }return r;
}
inline float supportHeight(float terrain,float feet,const std::vector<RoadSurface>& roads,Point2 p,float step=.65f){float h=terrain;for(auto& r:roads){float y=r.sample(p);if(y<=feet+step)h=std::max(h,y);}return h;}
inline float ceilingHeight(float feet,float head,const std::vector<RoadSurface>& roads,Point2 p){float result=std::numeric_limits<float>::infinity();for(const auto& r:roads){float y=r.sample(p)-.5f;if(y>feet+.05f)result=std::min(result,y);}return result;}
inline bool deckSideBlocks(const RoadSurface& r,Point2 from,Point2 to,float feet,float height){float a=r.sample(from),b=r.sample(to);return std::isfinite(b)&&b>feet+.65f&&b-.5f<feet+height && (!std::isfinite(a)||a-.5f>=feet+height);}
inline bool streetlightsOn(float daylight,float weatherFactor){return daylight*weatherFactor<.42f;}
}
