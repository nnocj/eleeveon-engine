#include "eleeveon/engine/PlanetaryTerrainLOD.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine::planet::stream;
int main(){Planet p;size_t maxTiles=0,checks=0,vertices=0;for(int face=0;face<6;++face){for(int x:{0,1,side/2-1,side/2,side-2,side-1})for(int y:{0,1,side/2-1,side/2,side-2,side-1}){Key center{face,x,y};auto n=nearKeys(center);auto d=coverage(center);assert(d.size()<=farCapacity);maxTiles=std::max(maxTiles,d.size());for(size_t i=0;i<d.size();++i){assert(d[i].depth>=farLevel&&d[i].depth<=level);for(auto k:n)assert(!contains(d[i],k));for(size_t j=i+1;j<d.size();++j)assert(!overlaps(d[i],d[j]));++checks;}
 // Each coarse ancestor covered exactly once by distant cells and fine physics cells.
 std::vector<LodKey> roots;auto add=[&](LodKey k){if(std::find(roots.begin(),roots.end(),k)==roots.end())roots.push_back(k);};for(auto k:n)add(ancestor(k,farLevel));for(auto k:d)add({k.face,k.x>>(k.depth-farLevel),k.y>>(k.depth-farLevel),farLevel});for(auto r:roots){int count=0;for(auto k:n)if(contains(r,k))++count;for(auto k:d)if(overlaps(r,k)){int width=1<<(level-k.depth);count+=width*width;}assert(count==(1<<(2*(level-farLevel))));}
 for(auto k:d){auto t=generateLod(p,k);for(int j=0;j<=farCells;j+=farCells)for(int i=0;i<=farCells;i+=farCells){auto v=t.vertices[j*farStride+i];auto g=geography(geographic(p,lodDirection(k,i,j)*p.radius));assert(std::abs(norm(v.position)-p.radius-std::max(g.elevation,g.waterElevation))<1e-6);++vertices;}}
 }}
 // Common LOD/near dyadic sample vertices coincide, including cube seams.
 for(int f=0;f<6;++f){Key n{f,side/2,side/2};auto near=generate(p,n);auto coarse=generateLod(p,ancestor(n,level-1));for(int j=0;j<=farCells/2;++j)for(int i=0;i<=farCells/2;++i)assert(norm(near.at(i*4,j*4).position-coarse.vertices[j*farStride+i].position)<1e-6);}
 DistantCache cache;cache.request({0,side/2,side/2});while(!cache.ready())assert(cache.pump(p,1)==1);assert(cache.pump(p,1)==0);for(int i=0;i<256;++i){cache.request({i%6,(i*127)%side,(i*139)%side});assert(cache.pump(p,1)<=1);assert(cache.tiles().size()<=farCapacity);for(const auto& t:cache.tiles())assert(std::find(cache.desired().begin(),cache.desired().end(),t.key)!=cache.desired().end());}cache.clear();assert(cache.tiles().empty()&&!cache.ready());std::cout<<"216 coverage cases, "<<checks<<" nonoverlapping LOD keys, "<<vertices<<" terrain vertices, maximum "<<maxTiles<<" distant tiles\n";
}
