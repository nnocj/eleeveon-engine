#include "eleeveon/engine/MarineEcology.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine::planet::marine;
int main(){Geo g=islandStart();auto water=sample(g);assert(water.navigable());double minT=10,maxT=-10;
 for(int i=0;i<1440;++i){auto m=surfaceMotion(g,water,i*60.);assert(std::isfinite(m.level())&&std::abs(m.tide)<=.870001&&std::abs(m.wave)<=1.009);minT=std::min(minT,m.tide);maxT=std::max(maxT,m.tide);assert(std::abs(surfaceMotion(lakeStart,sample(lakeStart),i*60.).tide)<1e-12);}assert(maxT-minT>.7);
 auto antiA=surfaceMotion({0,pi,0},water,100),antiB=surfaceMotion({0,-pi,0},water,100);assert(std::abs(antiA.level()-antiB.level())<1e-7);
 Vehicle sub;assert(sub.begin(g));double initial=sub.depth;for(int i=0;i<600;++i)sub.step(0,0,1,.05);assert(sub.depth>initial+2&&sub.ballast>=0&&sub.ballast<=1);double d=sub.depth;for(int i=0;i<600;++i)sub.step(0,0,0,.05);assert(sub.depth>=d-1);assert(sub.oxygenHours<Vehicle::oxygenCapacity&&sub.batteryKWh<Vehicle::batteryCapacity);assert(sub.blowBallast());assert(!sub.blowBallast());for(int i=0;i<2400&&sub.depth>.001;++i)sub.step(0,0,0,.05);assert(sub.depth<.001&&sub.blowAir==.75&&!sub.emergency);
 Vehicle boat;assert(boat.begin(g,false));for(int i=0;i<1000;++i)boat.step(.5,0,0,.05);assert(boat.depth==0&&std::abs(boat.speed)<=12.01);boat.batteryKWh=0;double v=std::abs(boat.speed);for(int i=0;i<200;++i)boat.step(1,0,0,.05);assert(std::abs(boat.speed)<=v+1e-9&&boat.batteryKWh==0);auto sonar=scan(sub);assert(sonar.down>=0);for(double r:sonar.range)assert(r>=10&&r<=180);
 int count=0;for(auto anchor:{g,lakeStart,riverStart})for(int y=-8;y<=8;++y)for(int x=-8;x<=8;++x)for(int m=0;m<4;++m){auto a=creature(anchor,x,y,m,123.);auto b=creature(anchor,x,y,m,123.);assert(a.species==b.species&&a.where.lat==b.where.lat&&a.where.lon==b.where.lon);if(a.species==Species::None)continue;auto w=sample(a.where);assert(w.navigable()&&a.where.alt<=w.surface&&a.where.alt>=w.bed+1-1e-8&&a.length>0);if(w.water==Water::River||w.water==Water::Lake)assert(a.species==Species::FreshwaterFish);else assert(a.species!=Species::FreshwaterFish);++count;}
 assert(count>100);std::cout<<"1440 tidal checks, ballast ascent and reserves, 9 sonar beams, "<<count<<" valid deterministic creature samples\n";}
