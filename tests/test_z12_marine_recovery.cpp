#include "eleeveon/engine/MarineRecovery.hpp"
#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
static void testPickup(region::Point p){MarineRecovery m;assert(m.begin(p));assert(!m.disembark());auto start=m.boat;for(int i=0;i<50;++i)m.update(.1,[](auto){return false;});assert(marineDistance(m.boat,start)==0&&m.trafficHold);bool pickup=false,aboard=false;for(int i=0;i<20000&&!m.ready();++i){auto old=m.boat;m.update(.1,[](auto){return true;});assert(marineDistance(old,m.boat)<=.701);assert(rescueWater(m.boat));if(m.phase==MarineRecovery::Pickup){pickup=true;assert(std::abs(marineDistance(m.boat,p)-5.5)<1e-6);}aboard|=m.aboard();}assert(pickup&&aboard&&m.ready()&&marineDistance(m.boat,rescueBerth)<1e-6&&m.disembark()&&!m.disembark());assert(m.phase==MarineRecovery::WalkingPier);for(int i=0;i<100&&m.phase!=MarineRecovery::Complete;++i){auto old=m.passengerPosition();m.update(.1,[](auto){return true;});assert(marineDistance(old,m.passengerPosition())<.2);}assert(m.phase==MarineRecovery::Complete&&marineDistance(m.passengerPosition(),m.pierPoint())<1e-6);assert(marineDistance(m.capsule,p)==0);}
int main(){
 for(auto p:{region::Point{1850,2000},region::Point{1680,2000},region::Point{2020,2000},region::Point{1850,1830}})testPickup(p);
 // The ferry lane near its island terminal is not a safe stationary pickup.
 MarineRecovery nearLane;assert(!nearLane.begin({1850,2120})&&nearLane.phase==MarineRecovery::Blocked);
 for(int start=0;start<300;start+=15){MarineRecovery m;assert(m.begin({1850,2000}));for(int i=0;i<20000&&!m.ready();++i){double now=start+i*.1;m.update(.1,[&](auto next){return rescueFerryClear(m.boat,next,now);});auto f=resortFerryPose(float(now));auto q=marineAtlas(m.boat);assert(std::hypot(q.x-f.p.x,q.z-f.p.z)*Terrain::scale>14.);}assert(m.ready());}
 std::cout<<"20 ferry departure phases cleared with >14 m separation\n";
 MarineRecovery invalid;assert(!invalid.begin({3100,2000})&&invalid.phase==MarineRecovery::Blocked);
 for(int k:{0,5}){Flight f;assert(f.selectVehicle(k));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit);assert(f.startReturn());for(int i=0;i<1800000&&!f.failed&&!f.landed;++i)f.step(.02);assert(f.landed&&!f.failed);auto q=surfaceFlightPosition(f.planet,f.p,f.time);testPickup({q.x,q.z});auto b=recoveredBoosterPose(f.planet,f.booster,f.separationTime);assert(b.valid&&std::hypot(b.x-boosterLandingSite.x,b.z-boosterLandingSite.z)<8.1);assert(b.tower==(k==5));std::cout<<vehicles[k].name<<" marine pickup complete; booster at "<<b.x<<","<<b.z<<"\n";}
}
