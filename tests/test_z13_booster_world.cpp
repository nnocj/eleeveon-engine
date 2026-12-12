#include "eleeveon/engine/BoosterWorld.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;using namespace eleeveon::engine::space;
int main(){
 assert(recoveryLand(boosterLandingSite.x,boosterLandingSite.z));
 assert(boosterGroundObstacle(3100,1600));assert(boosterFacilitySolid(3108,30,1600));assert(!boosterFacilitySolid(3100,60,1600));assert(!boosterGroundObstacle(3150,1600));
 for(int i=0;i<int(vehicles.size());++i){Flight f;assert(f.selectVehicle(i));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;
  bool localDescent=false,approach=false;double backlog=0;for(int j=0;j<100000&&(f.automatic||f.booster.active());++j){f.step(.02);auto q=boosterWorldPose(f);if(q.local&&f.booster.active()){localDescent=true;assert(std::abs(q.centerY-q.contact.y-(q.tower?-7.:7.))<1e-8);approach|=q.contact.y<100.;}}
  auto q=boosterWorldPose(f);assert(f.orbit&&!f.failed&&localDescent&&approach&&q.local&&q.secured&&!q.failed);assert(recoveryLand(q.contact.x,q.contact.z));assert(std::hypot(q.contact.x-3100,q.contact.z-1600)<8.);assert(std::abs(q.contact.y-(q.tower?30.:5.))<.01);assert(q.speed<1e-5);if(q.tower)assert(q.arms>=.95);
  f.time+=1000000.;auto after=boosterWorldPose(f);assert(norm(after.contact-q.contact)<1e-7); // independent of crew clock
  advanceIndependentBooster(f,backlog,1000000.);assert(backlog==0&&norm(boosterWorldPose(f).contact-q.contact)<1e-7);
  std::cout<<vehicles[i].name<<" ground contact "<<q.contact.x<<","<<q.contact.z<<" height "<<q.contact.y<<"\n";
 }
 Flight f;f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;for(int i=0;i<100000&&!f.separated;++i)f.step(.02);assert(f.separated&&f.booster.active());double backlog=0,old=f.booster.elapsed,fuel=f.booster.fuel;advanceIndependentBooster(f,backlog,100.);assert(f.booster.elapsed>old&&f.booster.elapsed<=old+20.001&&f.booster.fuel<=fuel&&backlog>79.99);for(int i=0;i<1000&&f.booster.active();++i)advanceIndependentBooster(f,backlog,20.);assert(boosterWorldPose(f).secured&&backlog==0);
}
