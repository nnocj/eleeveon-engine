#include "eleeveon/engine/PlanetaryTerrainStream.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine::planet::stream;
int main(){Planet p;unsigned shared=0,contacts=0;
 for(int f=0;f<6;++f){for(Key k: {Key{f,0,side/2},Key{f,side-1,side/2},Key{f,side/2,0},Key{f,side/2,side-1},Key{f,side/2,side/2}}){auto a=generate(p,k);for(auto off: {std::array<int,2>{-1,0},{1,0},{0,-1},{0,1}}){auto b=generate(p,adjacent(k,off[0],off[1]));for(int n=0;n<=cells;++n){auto v=a.at(off[0]<0?0:off[0]>0?cells:n,off[1]<0?0:off[1]>0?cells:n);double best=1e10;for(int j=0;j<=cells;++j)for(int i=0;i<=cells;++i)best=std::min(best,norm(v.position-b.at(i,j).position));assert(best<1e-6);++shared;}}
 for(int j=0;j<cells;++j)for(int i=0;i<cells;++i){auto d=vertexDirection(k,i,j);auto g=geographic(p,d*p.radius);auto addr=address(d);if(!(addr.key==k))continue;auto h=contact(p,a,addr,d);assert(h.ready&&std::abs(h.altitude-(norm(a.at(i,j).position)-p.radius))<1e-5);++contacts;}}
 }
 for(int i=0;i<6;++i){Survey s;assert(s.begin(i));for(int n=0;n<9;++n)s.update();assert(s.cache.tiles().size()<=capacity);auto start=s.location;unsigned walked=0, crossings=0;auto last=address(eleeveon::engine::global::unit(s.location)).key;for(int n=0;n<5000;++n){s.update();if(s.step(4,0,.1))++walked;else if(!s.step(0,4,.1))s.step(-4,0,.1);assert(s.cache.tiles().size()<=capacity);auto now=address(eleeveon::engine::global::unit(s.location)).key;if(!(now==last)){++crossings;last=now;}auto h=s.cache.sample(p,s.location);assert(h.ready&&h.solid&&!h.authored&&std::abs(h.altitude-s.location.alt)<1e-5);}assert(walked>100&&crossings>=2);assert(eleeveon::engine::global::distance(start,s.location)>50);std::cout<<continents[i].name<<" survey walked "<<walked<<" steps, "<<crossings<<" tile crossings\n";s.end();assert(s.cache.tiles().empty());}
 // Missing geometry must not be treated as a floor. Authored locations and open water are distinguishable.
 Cache missing;assert(!missing.sample(p,{0,0,0}).ready);
 Geo home=atlasToGeo(p,2000,2000);missing.request(address(eleeveon::engine::global::unit(home)).key);missing.pump(p);assert(missing.sample(p,home).authored);
 Geo ocean{0,-pi/2,0};assert(!geography(ocean).land&&!geography(ocean).ice);missing.request(address(eleeveon::engine::global::unit(ocean)).key);missing.pump(p);auto wet=missing.sample(p,ocean);assert(wet.ready&&!wet.solid);
 Cache c;for(int i=0;i<100;++i){c.request({i%6,(i*573)%side,(i*1097)%side});assert(c.pump(p,1)<=1);assert(c.tiles().size()<=capacity);}std::cout<<shared<<" shared edge vertices; "<<contacts<<" exact collision vertices\n";
}
