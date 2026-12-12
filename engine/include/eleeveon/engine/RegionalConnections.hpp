#pragma once
#include "RegionalStreets.hpp"
#include "RoadEngineering.hpp"
namespace eleeveon::engine {
struct RegionalConnection {std::string id; Point2 a,b; bool bridge=false;};
// Join each district to the already connected network using existing junction vertices.
// Reject steep ground corridors and bridge decks intersecting natural terrain.
inline std::vector<RegionalConnection> regionalConnections(const Terrain& terrain,std::vector<Point2> network,const std::vector<std::vector<RegionalStreet>>& districts){
 std::vector<RegionalConnection> result; std::vector<bool> joined(districts.size());
 auto distance=[](Point2 a,Point2 b){return std::hypot(a.x-b.x,a.z-b.z);};
 auto unique=[](std::vector<Point2>& p){std::sort(p.begin(),p.end(),[](auto a,auto b){return a.x<b.x||(a.x==b.x&&a.z<b.z);});p.erase(std::unique(p.begin(),p.end(),[](auto a,auto b){return a.x==b.x&&a.z==b.z;}),p.end());};
 for(size_t round=0;round<districts.size();++round){
  struct Candidate{size_t district;Point2 a,b;float length;};std::vector<Candidate> candidates;
  unique(network);for(size_t i=0;i<districts.size();++i)if(!joined[i]){std::vector<Point2> nodes;for(auto r:districts[i]){nodes.push_back(r.a);nodes.push_back(r.b);}unique(nodes);for(auto p:nodes)for(auto q:network){float d=distance(p,q);if(d>=100&&d<=18000)candidates.push_back({i,q,p,d});}}
  std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.length<b.length;});
  bool found=false;
  for(auto c:candidates){float ha=terrain.naturalHeight(c.a),hb=terrain.naturalHeight(c.b);if(ha<2||hb<2)continue;
   int steps=std::max(2,int(std::ceil(c.length/50)));bool water=false,steep=false;float last=ha;
   for(int k=1;k<=steps;++k){float u=float(k)/steps;float h=terrain.naturalHeight({c.a.x+(c.b.x-c.a.x)*u,c.a.z+(c.b.z-c.a.z)*u});water|=h<.5f;steep|=std::abs(h-last)>.08f*c.length*Terrain::scale/steps;last=h;}
   if(!water&&steep)continue;
   if(water){auto profile=makeRoadSurface(terrain,{c.a,c.b},140,true);bool safe=true;for(size_t k=1;k<profile.heights.size();++k){float d=(profile.sections[k].distance-profile.sections[k-1].distance)*Terrain::scale;if(std::abs(profile.heights[k]-profile.heights[k-1])>.08f*d+.001f||profile.heights[k]<terrain.naturalHeight(profile.sections[k].center)+.1f){safe=false;break;}}if(!safe)continue;}
   result.push_back({"regional_connector_"+std::to_string(c.district),c.a,c.b,water});joined[c.district]=true;for(auto r:districts[c.district]){network.push_back(r.a);network.push_back(r.b);}found=true;break;
  }if(!found)break;
 }return result;
}
}
