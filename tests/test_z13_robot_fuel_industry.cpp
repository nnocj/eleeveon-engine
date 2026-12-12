#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/OrbitalFuelTender.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace eleeveon::engine::space;
static bool close(double a,double b){return std::abs(a-b)<1e-5;}
int main(){
 OrbitalFuelTender t;auto& i=t.industry;const int b=moonBody;
 t.stock[b]=0;i.surfaceStock=RobotFuelSite::surfaceCapacity;
 double initial=i.sites[b].reserve;
 t.advanceIndustry(.5);assert(i.sites[b].mined==0);
 t.advanceIndustry(.5);assert(i.sites[b].raw>0&&t.stock[b]==0);
 t.advanceIndustry(1);assert(i.sites[b].refined>0&&t.stock[b]==0);
 t.advanceIndustry(1);assert(i.sites[b].cargo>0&&t.stock[b]==0);
 t.advanceIndustry(1);assert(t.stock[b]>0);
 for(int j=0;j<bodyCount;++j)assert(i.sites[j].satellite==!celestial[j].solid);
 auto& s=i.sites[b];assert(close(initial,s.reserve+s.raw+s.refined+s.cargo+s.waste+s.delivered+s.surfaceDelivered));
 auto before=t.stock[b];t.advanceIndustry(-3);t.advanceIndustry(INFINITY);assert(t.stock[b]==before);
 i.surfaceStock=100.;t.advanceIndustry(10);assert(i.surfaceStock>100.&&i.surfaceStock<=RobotFuelSite::surfaceCapacity);
 t.advanceIndustry(1000000);assert(t.stock[b]<=RobotFuelSite::depotCapacity);assert(s.reserve>=0&&s.raw<=RobotFuelSite::rawCapacity&&s.cargo<=RobotFuelSite::cargoCapacity&&s.refined<=RobotFuelSite::refinedCapacity);
 assert(close(initial,s.reserve+s.raw+s.refined+s.cargo+s.waste+s.delivered+s.surfaceDelivered));
 auto extracted=s.mined;t.advanceIndustry(1000);assert(close(s.mined,extracted));
 t.stock[b]-=50000;t.advanceIndustry(3);assert(t.stock[b]==RobotFuelSite::depotCapacity);
 assert(close(initial,s.reserve+s.raw+s.refined+s.cargo+s.waste+s.delivered+s.surfaceDelivered));
 // Finite resource exhaustion and no production when robots are offline.
 RobotFuelSite exhausted;exhausted.reserve=10;exhausted.robots=1;double depot=0;for(int k=0;k<20;++k)exhausted.day(depot);assert(close(depot,6.5)&&close(exhausted.waste,3.5)&&exhausted.reserve==0);
 RobotFuelSite offline;offline.robots=0;double empty=0;assert(!offline.day(empty)&&empty==0);
 // The tender still transfers actual depot stock only, in a safe parking orbit.
 Flight f;f.vehicle=3;f.stage=1;f.dry=f.stageSpec(1).dry+vehicles[3].payload;f.fuel=0;f.launched=f.orbit=true;f.throttle=0;f.p={f.planet.radius+200000.,0,0};f.v={0,0,circularSpeed(f.planet,200000.)};Transfer tr;TransferExecution ex;
 t.stock[homeBody]=0;assert(!t.request(f,tr,ex));t.advanceIndustry(5);assert(t.stock[homeBody]>0);auto stock=t.stock[homeBody];assert(t.request(f,tr,ex));for(int k=0;k<10000&&t.active();++k)t.step(f,tr,ex,.1);assert(t.phase==OrbitalFuelTender::Phase::Complete);assert(close(stock-t.stock[homeBody],f.fuel));
 std::cout<<"Robot extraction, refining, delayed delivery, saturation, finite stock and orbital transfer passed\n";
}
