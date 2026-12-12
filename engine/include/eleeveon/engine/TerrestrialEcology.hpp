#pragma once
#include "NaturalLandscapes.hpp"
#include <array>
#include <cmath>
namespace eleeveon::engine::planet::ecology {
// Local, bounded wildlife paths. Habitat checks are independent of camera motion.
enum class Species {Deer,Hare,Bird};
struct Animal {Species species;Geo anchor;double radius,speed,phase;int site;};
inline bool habitat(Geo g,int site){auto t=geography(g);return t.land&&!t.ice&&!t.river&&!t.lake&&!t.authored&&t.continent==nature::sites[site].continent;}
inline Geo rawTrack(const Animal& a,double seconds){double cycle=2*pi*a.radius/a.speed;double angle=std::remainder(seconds,cycle)*a.speed/a.radius+a.phase;auto g=nature::surface(geology::offset(a.anchor,a.radius*std::cos(angle),a.radius*std::sin(angle)));if(a.species==Species::Bird)g.alt+=16+4*std::sin(angle*2);return g;}
inline Geo track(const Animal& a,double seconds){auto g=rawTrack(a,seconds);if(habitat(g,a.site))return g;auto p=a.anchor;if(a.species==Species::Bird)p.alt+=16;return p;}
inline const std::array<Animal,36>& animals(){static const auto list=[] {std::array<Animal,36> a{};for(unsigned i=0;i<a.size();++i){int site=i<20?0:i<26?4:5;auto species=i<8?Species::Deer:i<14||i>=32?Species::Hare:Species::Bird;double speed=species==Species::Deer?1.6:species==Species::Hare?.9:7.;double r=species==Species::Bird?55:12+18*nature::hash(i+50);Geo g=nature::surface(geology::offset(nature::sites[site].centre,(nature::hash(i+200)-.5)*200,(nature::hash(i+500)-.5)*200));Animal animal{species,g,r,speed,2*pi*nature::hash(i+300),site};bool valid=habitat(g,site);for(int j=0;j<128&&valid;++j){auto p=rawTrack(animal,j*(2*pi*r/speed)/128);valid=habitat(p,site);}if(!valid)animal.anchor=nature::surface(nature::sites[site].centre);a[i]=animal;}return a;}();return list;}
inline const char* name(Species s){return s==Species::Deer?"Woodland deer":s==Species::Hare?"Hare":"Wild bird";}
enum class Resource {Timber,Iron,Grain};
inline const char* name(Resource r){return r==Resource::Timber?"Timber":r==Resource::Iron?"Iron ore":"Grain";}
inline constexpr double packCapacity=50.;
inline constexpr double oreCapacity=180000.,grainCapacity=2400.;
inline double treeCapacity(size_t i){return std::max(0.,nature::forest()[i].height*35.);}
inline Geo workPoint(Resource r){return nature::surface(geology::offset(nature::sites[r==Resource::Iron?4:5].centre,0,-45));}
inline int nearestTree(Geo g){int found=-1;double best=8.;for(size_t i=0;i<nature::forest().size();++i){if(treeCapacity(i)<=0)continue;auto d=global::distance(g,nature::forest()[i].at);if(d<best){best=d;found=int(i);}}return found;}
struct Ledger {
 std::array<double,100> trees{}; double ore=oreCapacity,grain=grainCapacity;
 std::array<double,3> carried{},stored{},regrown{};
 Ledger(){for(size_t i=0;i<trees.size();++i)trees[i]=treeCapacity(i);}
 double load()const{return carried[0]+carried[1]+carried[2];}
 double forestStock()const{double n=0;for(auto x:trees)n+=x;return n;}
 // Regrowth is explicitly bounded by available habitat and elapsed simulated time.
 void advance(double seconds){if(!std::isfinite(seconds)||seconds<=0)return;double days=seconds/86400.;for(size_t i=0;i<trees.size();++i){double a=std::min(treeCapacity(i)-trees[i],days*.8);trees[i]+=a;regrown[0]+=a;}double a=std::min(grainCapacity-grain,days*45.);grain+=a;regrown[2]+=a;}
 double collect(Resource r,Geo g,double seconds){if(!std::isfinite(seconds)||seconds<=0||!std::isfinite(g.lat)||!std::isfinite(g.lon))return 0;double* stock=nullptr;double floor=0,rate=0;switch(r){case Resource::Timber:{auto i=nearestTree(g);if(i<0||!habitat(g,0))return 0;stock=&trees[i];floor=treeCapacity(i)*.65;rate=1.5;break;}case Resource::Iron:if(global::distance(g,workPoint(r))>12||!habitat(g,4))return 0;stock=&ore;rate=3;break;case Resource::Grain:if(global::distance(g,workPoint(r))>12||!habitat(g,5))return 0;stock=&grain;rate=2;break;}
 if(!stock)return 0;double n=std::max(0.,std::min({*stock-floor,packCapacity-load(),rate*std::min(seconds,1.)}));*stock-=n;carried[size_t(r)]+=n;return n;}
 bool unload(Geo g){bool atDepot=false;for(int i:{0,4,5})if(global::distance(g,nature::sites[i].centre)<12&&habitat(g,i))atDepot=true;if(!atDepot||load()<=0)return false;for(size_t i=0;i<3;++i){stored[i]+=carried[i];carried[i]=0;}return true;}
};
}
