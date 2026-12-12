#include "eleeveon/engine/GlobalNavigation.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine::planet::marine;
int main(){
 chart::Catalogue c;c.reset();c.addInfrastructure();
 for(auto o:discoveries()){auto a=c.search(o.name);assert(!a.empty()&&a[0].name==o.name&&a[0].location.alt==o.where.alt&&eleeveon::engine::global::distance(a[0].location,o.where)<1e-7);}
 assert(c.search("underwater discovery",20).size()==5);assert(c.search("island").size()>=4);
 auto fall=c.search("waterfall");assert(!fall.empty()&&sample(fall[0].location).rapids);
 double prior=-1e9;int samples=0;for(int i=0;i<=20;++i){auto g=cascadeEdge(0,i/20.);auto s=sample(g);assert(s.water==Water::River&&s.surface>=prior-1e-6);prior=s.surface;for(int j=-1;j<=1;++j){auto e=sample(cascadeEdge(j,i/20.));assert(e.water==Water::River);++samples;}}
 auto a=rockArch();auto f=frame(Planet{},a);auto g=[&](double x,double y,double z){return geographic(Planet{},f.global({x,y,z}));};assert(!obstacleClear(g(18,13,0))&&!obstacleClear(g(0,29,0)));for(int z=-30;z<=30;++z){auto q=g(0,13,z);auto w=sample(q);assert(w.navigable()&&q.alt>=w.bed+2&&q.alt<w.surface&&obstacleClear(q));}
 auto ber=c.search("ferry berth");assert(ber.size()==1&&sample(ber[0].location).depth>=5);Vehicle ferry;assert(ferry.begin(harbourBerth(),VehicleProfile::Ferry));assert(!ferry.submarine&&ferry.batteryKWh==900);ferry.heading=pi/2;auto start=ferry.location;for(int i=0;i<2000;++i){ferry.step(.5,0,0,.05);assert(ferry.depth==0&&obstacleClear(ferry.location,10));}assert(ferry.batteryKWh<900&&eleeveon::engine::global::distance(start,ferry.location)>50);
 Vehicle approach;assert(approach.begin(harbourBerth(),VehicleProfile::Ferry));approach.heading=-pi/2;bool stopped=false;for(int i=0;i<2500;++i){if(!approach.step(1,0,0,.05))stopped=true;assert(obstacleClear(approach.location,10));}assert(stopped&&std::abs(approach.speed)<.1);
 Vehicle sub;assert(sub.begin(deepStart,VehicleProfile::DeepSurvey));sub.location=g(0,13,30);sub.depth=sub.targetDepth=-sub.location.alt;sub.heading=0;bool passed=false;for(int i=0;i<900;++i){sub.step(.7,0,0,.05);assert(obstacleClear(sub.location));auto q=f.local(position(Planet{},sub.location));if(q.z<-15){passed=true;break;}}assert(passed);
 for(auto b:pierBoxes()){auto q=geographic(Planet{},frame(Planet{},b.origin).global(b.centre));assert(!obstacleClear(q));}
 std::cout<<"Marine catalogue search and exact coordinates; "<<samples<<" cascade samples; 61 clear arch points; 5 pier obstacles; 2000 ferry steps; blocked pier approach; simulated submarine passage through arch\n";
}
