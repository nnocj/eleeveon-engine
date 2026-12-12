#pragma once
#include "RoadEngineering.hpp"
#include <numeric>
#include <functional>
namespace eleeveon::engine {
struct RoadJoin {size_t a,b,ia,ib; Point2 point;};
struct CrossingClearance {float freeHeight=5.5f,deckThickness=.5f;};
// Geometry is immutable during the height solve. Discover nearby vertices and
// segment intersections once, in the same deterministic order as the legacy scan.
struct RoadTopology {
 struct Crossing {size_t upper,lower,i,j;Point2 point;float center,reach;};
 std::vector<RoadJoin> joins;
 std::vector<Crossing> crossings;
 std::vector<std::vector<size_t>> verticesByX;
 explicit RoadTopology(const std::vector<RoadSurface>& roads,const std::vector<int>& levels,bool findCrossings=true):verticesByX(roads.size()){
  for(size_t k=0;k<roads.size();++k){auto& ids=verticesByX[k];ids.resize(roads[k].sections.size());std::iota(ids.begin(),ids.end(),size_t(0));std::sort(ids.begin(),ids.end(),[&](size_t a,size_t b){return roads[k].sections[a].center.x<roads[k].sections[b].center.x;});}
  for(size_t a=0;a<roads.size();++a)for(size_t b=a+1;b<roads.size();++b){const auto& r=roads[a];const auto& s=roads[b];if(r.sections.empty()||s.sections.empty())continue;
   for(size_t i=0;i<r.sections.size();++i){auto p=r.sections[i].center;std::vector<size_t> matches;
    nearbyVertices(roads,b,p,[&](size_t j){bool ends=i==0||i+1==r.sections.size()||j==0||j+1==s.sections.size();if(levels[a]==levels[b]||ends)matches.push_back(j);});
    std::sort(matches.begin(),matches.end());for(auto j:matches)joins.push_back({a,b,i,j,p});
   }
  }
  if(!findCrossings)return;
  // Lightweight block bounds only: no copies of road height/section arrays.
  std::vector<std::vector<RoadSurface::Block>> blocks(roads.size());
  for(size_t k=0;k<roads.size();++k){const auto& s=roads[k].sections;for(size_t i=1;i<s.size();i+=32){size_t end=std::min(i+32,s.size());auto p=s[i-1].center;RoadSurface::Block b{i,end,p.x,p.z,p.x,p.z};for(size_t j=i;j<end;++j){auto q=s[j].center;b.x0=std::min(b.x0,q.x);b.x1=std::max(b.x1,q.x);b.z0=std::min(b.z0,q.z);b.z1=std::max(b.z1,q.z);}blocks[k].push_back(b);}}
  for(size_t a=0;a<roads.size();++a)for(size_t b=0;b<roads.size();++b){if(levels[a]<=levels[b]||blocks[a].empty()||blocks[b].empty())continue;const auto& upper=roads[a];const auto& lower=roads[b];
   for(size_t i=1;i<upper.sections.size();++i){auto u=upper.sections[i-1].center,v=upper.sections[i].center;float x0=std::min(u.x,v.x),x1=std::max(u.x,v.x),z0=std::min(u.z,v.z),z1=std::max(u.z,v.z);
    for(const auto& block:blocks[b]){if(x1<block.x0||x0>block.x1||z1<block.z0||z0>block.z1)continue;
     for(size_t j=block.first;j<block.last;++j){auto c=lower.sections[j-1].center,d=lower.sections[j].center;if(x1<std::min(c.x,d.x)||x0>std::max(c.x,d.x)||z1<std::min(c.z,d.z)||z0>std::max(c.z,d.z))continue;Point2 p;if(!crossing(u,v,c,d,p))continue;
      auto near=[&](const RoadSurface& r){return std::hypot(p.x-r.sections.front().center.x,p.z-r.sections.front().center.z)<.05f||std::hypot(p.x-r.sections.back().center.x,p.z-r.sections.back().center.z)<.05f;};if(near(upper)||near(lower))continue;
      float ul=std::hypot(v.x-u.x,v.z-u.z),ll=std::hypot(d.x-c.x,d.z-c.z);float sine=std::abs((v.x-u.x)*(d.z-c.z)-(v.z-u.z)*(d.x-c.x))/(ul*ll);
      crossings.push_back({a,b,i,j,p,upper.sections[i-1].distance+std::hypot(p.x-u.x,p.z-u.z),(lower.width+upper.width)*.5f/std::max(.05f,sine)+30.f});
     }
    }
   }
  }
 }
 template<class F> void nearbyVertices(const std::vector<RoadSurface>& roads,size_t k,Point2 p,F visit)const{const auto& r=roads[k];const auto& ids=verticesByX[k];auto first=std::lower_bound(ids.begin(),ids.end(),p.x-.05f,[&](size_t i,float x){return r.sections[i].center.x<x;});for(;first!=ids.end();++first){auto q=r.sections[*first].center;if(q.x>p.x+.05f)break;if(std::hypot(p.x-q.x,p.z-q.z)<.05f)visit(*first);}}
};
inline void relaxRoadJoins(std::vector<RoadSurface>& roads,const std::vector<RoadJoin>& joins,const std::vector<float>& grades){
 for(size_t i=0;i<roads.size();++i)limitGrade(roads[i],grades[i]);
 for(size_t pass=0;pass<roads.size()*2+1;++pass){bool changed=false;for(auto j:joins){auto& a=roads[j.a].heights[j.ia];auto& b=roads[j.b].heights[j.ib];float h=std::max(a,b);changed|=std::abs(a-b)>.0001f;a=b=h;}for(size_t i=0;i<roads.size();++i)limitGrade(roads[i],grades[i]);if(!changed)break;}
}
inline std::vector<RoadJoin> connectProfiles(std::vector<RoadSurface>& roads,const std::vector<int>& levels,const std::vector<float>& grades){RoadTopology topology(roads,levels,false);relaxRoadJoins(roads,topology.joins,grades);return std::move(topology.joins);}
inline void relaxCrossings(std::vector<RoadSurface>& roads,const std::vector<int>& levels,const std::vector<float>& grades,const RoadTopology& topology,CrossingClearance spec){
 for(size_t pass=0;pass<roads.size();++pass){bool changed=false;size_t n=0;
  for(size_t a=0;a<roads.size();++a)for(size_t b=0;b<roads.size();++b){if(levels[a]<=levels[b])continue;auto& upper=roads[a];const auto& lower=roads[b];
   while(n<topology.crossings.size()&&topology.crossings[n].upper==a&&topology.crossings[n].lower==b){const auto& c=topology.crossings[n++];float required=std::max(lower.heights[c.j-1],lower.heights[c.j])+spec.freeHeight+spec.deckThickness;
    auto it=std::lower_bound(upper.sections.begin(),upper.sections.end(),c.center-c.reach,[](const RoadSection& s,float x){return s.distance<x;});for(;it!=upper.sections.end()&&it->distance<=c.center+c.reach;++it){size_t k=size_t(it-upper.sections.begin());if(std::abs(it->distance-c.center)<=c.reach&&upper.heights[k]<required){upper.heights[k]=required;changed=true;}}
   }
   limitGrade(upper,grades[a]);
  }if(!changed)break;
 }
}
inline void enforceCrossingClearance(std::vector<RoadSurface>& roads,const std::vector<int>& levels,const std::vector<float>& grades,CrossingClearance spec={}){RoadTopology topology(roads,levels);relaxCrossings(roads,levels,grades,topology,spec);}
inline bool solveRoadProfiles(std::vector<RoadSurface>& roads,const std::vector<int>& levels,const std::vector<float>& grades,CrossingClearance spec={},size_t maxPasses=16,const std::function<void()>& topologyReady={}){
 if(maxPasses==0||levels.size()!=roads.size()||grades.size()!=roads.size())return false;
 const RoadTopology topology(roads,levels);if(topologyReady)topologyReady();
 for(size_t pass=0;pass<maxPasses;++pass){std::vector<std::vector<float>> before;before.reserve(roads.size());for(const auto& r:roads)before.push_back(r.heights);relaxRoadJoins(roads,topology.joins,grades);relaxCrossings(roads,levels,grades,topology,spec);bool changed=false;for(size_t i=0;i<roads.size();++i)for(size_t j=0;j<roads[i].heights.size();++j)if(std::abs(roads[i].heights[j]-before[i][j])>.0001f)changed=true;if(!changed)return true;}
 return false;
}
inline float lampContribution(Point3 p,Point3 lamp,float radius){float d=std::sqrt((p.x-lamp.x)*(p.x-lamp.x)+(p.y-lamp.y)*(p.y-lamp.y)+(p.z-lamp.z)*(p.z-lamp.z));float f=std::clamp(1-d/radius,0.f,1.f);return f*f;}
}
