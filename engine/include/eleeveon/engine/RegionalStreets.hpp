#pragma once
#include "DevelopmentSites.hpp"
#include <string>
#include <queue>
namespace eleeveon::engine {
struct RegionalStreet {std::string id; Point2 a,b;};
inline std::vector<RegionalStreet> regionalStreets(const Terrain& terrain,const DevelopmentSite& site){
 const auto cells=surveyDevelopment(terrain,site,100); std::vector<RegionalStreet> out;
 std::vector<std::vector<size_t>> links(cells.size());
 for(size_t i=0;i<cells.size();++i)if(cells[i].suitable)for(size_t j=i+1;j<cells.size();++j)if(cells[j].suitable){
 auto a=cells[i].centre,b=cells[j].centre;float dx=std::abs(a.x-b.x),dz=std::abs(a.z-b.z);
 if(!((dx<1&&std::abs(dz-1000)<1)||(dz<1&&std::abs(dx-1000)<1)))continue;
 bool safe=true;float last=terrain.naturalHeight(a);
 for(int k=1;k<=20;++k){float t=k/20.f;Point2 p{a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t};float h=terrain.naturalHeight(p);if(h<2||std::abs(h-last)>.4f){safe=false;break;}last=h;}
 if(safe){links[i].push_back(j);links[j].push_back(i);}
 }
 std::vector<bool> seen(cells.size());std::vector<size_t> best;
 for(size_t i=0;i<cells.size();++i)if(!seen[i]&&!links[i].empty()){std::vector<size_t> group{i};seen[i]=true;for(size_t k=0;k<group.size();++k)for(auto j:links[group[k]])if(!seen[j]){seen[j]=true;group.push_back(j);}if(group.size()>best.size())best=std::move(group);}
 for(auto i:best)for(auto j:links[i])if(i<j)out.push_back({std::string("regional_")+site.id+"_"+std::to_string(i)+"_"+std::to_string(j),cells[i].centre,cells[j].centre});
 return out;
}
}
