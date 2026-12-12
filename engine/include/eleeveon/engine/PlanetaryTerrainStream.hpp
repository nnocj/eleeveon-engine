#pragma once
#include "PlanetaryGeography.hpp"
#include "NaturalLandscapes.hpp"
#include "ContinentalAirportServices.hpp"
#include "GlobalPlanetSpec.hpp"
#include <array>
#include <vector>
#include <cstdint>
namespace eleeveon::engine::planet::stream {
// Fixed-resolution cube-sphere tiles. Integer edge coordinates are shared by
// adjacent tiles; positions are double precision body-fixed SI metres.
inline constexpr int level=15, side=1<<level, cells=16, stride=cells+1;
inline constexpr size_t capacity=9;
struct Key {int face=0,x=0,y=0;bool operator==(Key b)const{return face==b.face&&x==b.x&&y==b.y;}};
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec normalized(Vec d){return d*(1./norm(d));}
inline Vec direction(int face,double u,double v){
 switch(face){case 0:return normalized({1,u,v});case 1:return normalized({-1,u,v});case 2:return normalized({u,1,v});case 3:return normalized({u,-1,v});case 4:return normalized({u,v,1});default:return normalized({u,v,-1});}
}
struct Address{Key key;double u,v;};
inline Address address(Vec d){double a=std::abs(d.x),b=std::abs(d.y),c=std::abs(d.z),u,v;int face;
 if(a>=b&&a>=c){face=d.x>=0?0:1;u=d.y/a;v=d.z/a;}else if(b>=c){face=d.y>=0?2:3;u=d.x/b;v=d.z/b;}else{face=d.z>=0?4:5;u=d.x/c;v=d.y/c;}
 double x=std::clamp((u+1)*.5*side,0.,double(side)),y=std::clamp((v+1)*.5*side,0.,double(side));
 int i=std::min(side-1,int(x)),j=std::min(side-1,int(y));return {{face,i,j},x-i,y-j};
}
inline Vec vertexDirection(Key k,int i,int j){return direction(k.face,2.*(k.x*cells+i)/(side*cells)-1,2.*(k.y*cells+j)/(side*cells)-1);}
inline Key adjacent(Key k,int dx,int dy){int x=k.x+dx,y=k.y+dy;if(x>=0&&x<side&&y>=0&&y<side)return {k.face,x,y};return address(direction(k.face,2.*(x+.5)/side-1,2.*(y+.5)/side-1)).key;}
struct Vertex{Vec position; GeographyRGB color;bool solid=false,authored=false;};
struct Tile {Key key;std::array<Vertex,stride*stride> vertices;const Vertex& at(int i,int j)const{return vertices[j*stride+i];}};
inline Tile generate(Planet p,Key k){Tile t{};t.key=k;for(int j=0;j<=cells;++j)for(int i=0;i<=cells;++i){auto d=vertexDirection(k,i,j);auto g=geographic(p,d*p.radius);auto a=geography(g);double height=std::max(a.elevation,a.waterElevation);bool solid=(a.land&&!a.river&&!a.lake)||a.ice;t.vertices[j*stride+i]={d*(p.radius+height),geographyColour(a),solid,a.authored};}return t;}
struct Contact{bool ready=false,solid=false,authored=false;double altitude=0;};
inline Contact contact(Planet p,const Tile& t,Address a,Vec d){
 double x=a.u*cells,y=a.v*cells;int i=std::min(cells-1,int(x)),j=std::min(cells-1,int(y));double fx=x-i,fy=y-j;
 const auto& v0=t.at(i,j);const auto& v1=fx>=fy?t.at(i+1,j):t.at(i,j+1);const auto& v2=t.at(i+1,j+1);
 // Intersect the same triangle drawn by the renderer, not an unrelated height function.
 auto n=cross(v1.position-v0.position,v2.position-v0.position);double denom=dot(n,d);if(std::abs(denom)<1e-12)return {};
 double r=dot(n,v0.position)/denom;if(!std::isfinite(r)||r<=0)return {};
 return {true,v0.solid&&v1.solid&&v2.solid,v0.authored||v1.authored||v2.authored,r-p.radius};
}
class Cache {
 std::vector<Tile> tiles_;std::vector<Key> desired_;
public:
 Cache(){tiles_.reserve(capacity);desired_.reserve(capacity);}
 void clear(){tiles_.clear();desired_.clear();}
 const std::vector<Tile>& tiles()const{return tiles_;}
 const Tile* find(Key k)const{for(const auto& t:tiles_)if(t.key==k)return &t;return nullptr;}
 void request(Key center){desired_.clear();desired_.push_back(center);for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dx&&!dy)continue;auto k=adjacent(center,dx,dy);if(std::find(desired_.begin(),desired_.end(),k)==desired_.end())desired_.push_back(k);}
 tiles_.erase(std::remove_if(tiles_.begin(),tiles_.end(),[&](const Tile& t){return std::find(desired_.begin(),desired_.end(),t.key)==desired_.end();}),tiles_.end());}
 // Caller supplies a per-frame generation budget. No global allocation.
 unsigned pump(Planet p,unsigned budget=1){unsigned built=0;for(auto k:desired_)if(built<budget&&!find(k)){tiles_.push_back(generate(p,k));++built;}return built;}
 Contact sample(Planet p,Geo g)const{auto d=global::unit(g);auto a=address(d);auto t=find(a.key);return t?contact(p,*t,a,d):Contact{};}
};
struct Survey {
 Planet planet;Geo location{};Cache cache;bool active=false;int region=0;double heading=0,pitch=0;const char* status="Select a continental survey";
 bool begin(int index){if(index<0||index>=int(continents.size()))return false;auto c=continents[index];Geo g{c.latitude,c.longitude,0};if(index==5)g.lat=-80*deg;
 // Find a safe survey start without touching the authored regional world.
 bool found=false;for(int n=0;n<64;++n){Geo q{std::clamp(g.lat+.002*(n/8),-pi/2,pi/2),std::remainder(g.lon+.002*(n%8),2*pi),0};auto a=geography(q);if(!(a.land||a.ice)||a.authored||a.river||a.lake)continue;cache.clear();cache.request(address(global::unit(q)).key);cache.pump(planet);auto h=cache.sample(planet,q);if(h.ready&&h.solid&&!h.authored){location=q;location.alt=h.altitude;found=true;break;}}
 if(!found){cache.clear();status="No safe survey start";return false;}active=true;region=index;heading=pitch=0;status="Survey terrain ready";return true;}
 bool beginInfrastructure(int index){if(index<0||index>=int(infrastructure::sites.size()))return false;auto site=infrastructure::sites[index];auto q=infrastructure::entrance(site);cache.clear();cache.request(address(global::unit(q)).key);cache.pump(planet);auto h=cache.sample(planet,q);if(!h.ready||!h.solid||h.authored||infrastructure::blocked(q)){end();return false;}location=q;location.alt=h.altitude;region=site.continent-1;heading=pi/2;pitch=0;active=true;status="Airport survey ready";return true;}
 bool beginVolcano(int index){if(index<0||index>=int(geology::volcanoes.size()))return false;auto q=geology::lookout(geology::volcanoes[index]);cache.clear();cache.request(address(global::unit(q)).key);cache.pump(planet);auto h=cache.sample(planet,q);if(!h.ready||!h.solid||h.authored){end();return false;}location=q;location.alt=h.altitude;region=4;heading=pitch=0;active=true;status="Volcanic research lookout";return true;}
 bool beginNature(int index){if(index<0||index>=int(nature::sites.size()))return false;auto site=nature::sites[index];auto q=geology::offset(site.centre,0,-(site.kind==nature::Kind::Forest?80.:site.kind==nature::Kind::Glacier?100.:45.));cache.clear();cache.request(address(global::unit(q)).key);cache.pump(planet);auto h=cache.sample(planet,q);if(!h.ready||!h.solid||h.authored){end();return false;}location=q;location.alt=h.altitude;region=site.continent-1;heading=pitch=0;active=true;status=site.name;return true;}
 void end(){active=false;cache.clear();}
 bool step(double east,double south,double dt){if(!active)return false;dt=std::clamp(dt,0.,.1);auto f=frame(planet,{location.lat,location.lon,0});auto q=geographic(planet,normalized(f.origin+(f.east*east+f.south*south)*dt)*planet.radius);
 if(infrastructure::blocked(q)||infrastructure::aircraftBlocked(q)){status="Building or parked aircraft obstacle";return false;}
 auto h=cache.sample(planet,q);if(!h.ready){status="Waiting for terrain tile";return false;}if(!h.solid||h.authored){status="Water or authored region boundary";return false;}
 double dist=global::distance(location,q);if(dist>1e-6&&std::abs(h.altitude-location.alt)>dist*.8+.02){status="Slope too steep";return false;}
 location=q;location.alt=h.altitude;cache.request(address(global::unit(location)).key);status="Survey terrain ready";return true;}
 void update(){if(active)cache.pump(planet,1);}
};
}
