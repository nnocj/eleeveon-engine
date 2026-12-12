#include "eleeveon/engine/NetworkProfiles.hpp"
#include <cassert>
using namespace eleeveon::engine;
RoadSurface make(std::vector<Point2> p,float h){RoadSurface r;r.sections=roadSections(p);r.width=40;r.heights.assign(r.sections.size(),h);return r;}
int main(){
 auto low=make({{0,-300},{0,300}},0);auto bridge=make({{-300,0},{300,0}},0);auto approach=make({{300,0},{900,0}},0);
 std::vector<RoadSurface> r{low,bridge,approach};
 assert(solveRoadProfiles(r,{0,1,0},{.08f,.08f,.08f}));
 assert(r[1].sample({0,0})>=6.f);assert(r[0].sample({0,0})==0);
 assert(std::abs(r[1].heights.back()-r[2].heights.front())<.001f);
 for(auto& road:r)for(size_t i=1;i<road.heights.size();++i)assert(std::abs(road.heights[i]-road.heights[i-1])<=.08f*(road.sections[i].distance-road.sections[i-1].distance)*Terrain::scale+.001f);
 assert(!solveRoadProfiles(r,{0,1,0},{.08f,.08f,.08f},{},0));
}
