#pragma once
#include "NetworkProfiles.hpp"
namespace eleeveon::engine {
struct RoadDiagnostics {size_t invalid=0, steep=0, lowClearance=0, disconnectedEnds=0; float maxGrade=0;};
inline RoadDiagnostics inspectRoadProfiles(const std::vector<RoadSurface>& roads,const std::vector<int>& levels,const std::vector<float>& grades,CrossingClearance spec={}){
 RoadDiagnostics out;if(levels.size()!=roads.size()||grades.size()!=roads.size()){out.invalid++;return out;}
 for(const auto& r:roads){if(r.sections.size()!=r.heights.size()){out.invalid++;return out;}for(float h:r.heights)if(!std::isfinite(h)){out.invalid++;return out;}}
 const RoadTopology topology(roads,levels);
 for(size_t i=0;i<roads.size();++i){const auto& r=roads[i];if(r.sections.size()<2)continue;
  for(size_t j=1;j<r.sections.size();++j){float d=(r.sections[j].distance-r.sections[j-1].distance)*Terrain::scale;if(d<=0){out.invalid++;continue;}float g=std::abs(r.heights[j]-r.heights[j-1])/d;out.maxGrade=std::max(out.maxGrade,g);if(g>grades[i]+.001f)out.steep++;}
  for(size_t end:{size_t(0),r.sections.size()-1}){bool connected=false;auto p=r.sections[end].center;for(size_t k=0;k<roads.size()&&!connected;++k){if(k==i)continue;topology.nearbyVertices(roads,k,p,[&](size_t j){if(std::abs(r.heights[end]-roads[k].heights[j])<.05f)connected=true;});}if(!connected)out.disconnectedEnds++;}
 }
 for(const auto& c:topology.crossings)if(roads[c.upper].sample(c.point)-roads[c.lower].sample(c.point)-spec.deckThickness<spec.freeHeight-.01f)out.lowClearance++;
 return out;
}
}
