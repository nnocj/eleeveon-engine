#include "eleeveon/engine/NetworkProfiles.hpp"
#include <cassert>
#include <array>
#include <iostream>
using namespace eleeveon::engine;
int main(){
 std::vector<RoadSurface> roads;std::vector<int> levels;
 auto add=[&](std::vector<Point2> path,int level){RoadSurface r;r.sections=roadSections(path);r.heights.assign(r.sections.size(),3);r.width=80;roads.push_back(std::move(r));levels.push_back(level);};
 add({{-300,-300},{300,-300},{300,300}},0);add({{-300,-300},{-300,300}},0);add({{-420,0},{420,0}},1);add({{0,-420},{0,420}},2);add({{300,300},{600,300}},0);add({{10000,10000},{11000,11000}},0);roads.push_back({});levels.push_back(1);
 const RoadTopology index(roads,levels);std::vector<RoadJoin> joins;std::vector<std::array<size_t,4>> crossings;
 for(size_t a=0;a<roads.size();++a)for(size_t b=a+1;b<roads.size();++b)for(size_t i=0;i<roads[a].sections.size();++i)for(size_t j=0;j<roads[b].sections.size();++j){auto p=roads[a].sections[i].center,q=roads[b].sections[j].center;bool ends=i==0||j==0||i+1==roads[a].sections.size()||j+1==roads[b].sections.size();if((levels[a]==levels[b]||ends)&&std::hypot(p.x-q.x,p.z-q.z)<.05f)joins.push_back({a,b,i,j,p});}
 for(size_t a=0;a<roads.size();++a)for(size_t b=0;b<roads.size();++b)if(levels[a]>levels[b])for(size_t i=1;i<roads[a].sections.size();++i)for(size_t j=1;j<roads[b].sections.size();++j){Point2 p;if(!crossing(roads[a].sections[i-1].center,roads[a].sections[i].center,roads[b].sections[j-1].center,roads[b].sections[j].center,p))continue;auto near=[&](size_t k){auto x=roads[k].sections.front().center,y=roads[k].sections.back().center;return std::hypot(p.x-x.x,p.z-x.z)<.05f||std::hypot(p.x-y.x,p.z-y.z)<.05f;};if(!near(a)&&!near(b))crossings.push_back({a,b,i,j});}
 if(joins.size()!=index.joins.size()||crossings.size()!=index.crossings.size()||joins.empty()||crossings.empty())return 1;
 for(size_t k=0;k<joins.size();++k){auto a=joins[k],b=index.joins[k];if(a.a!=b.a||a.b!=b.b||a.ia!=b.ia||a.ib!=b.ib)return 2;}
 for(size_t k=0;k<crossings.size();++k){auto a=crossings[k];auto b=index.crossings[k];if(a!=std::array<size_t,4>{b.upper,b.lower,b.i,b.j})return 3;}
 std::cout<<"Indexed road topology matches brute-force junctions and crossing order\n";
}
