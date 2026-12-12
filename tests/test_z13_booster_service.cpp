#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/BoosterService.hpp"
#include "eleeveon/engine/GlobalNavigation.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;using namespace eleeveon::engine::space;
int main(){unsigned samples=0;for(int id:{1,reusableStarship}){
 Flight f;assert(f.selectVehicle(id));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;
 for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&!f.failed&&f.startReturn());
 for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i)f.step(.02);assert(f.landed&&!f.failed&&BoosterService::secured(f));
 BoosterService s;assert(!s.request(f,false));assert(s.request(f,true));assert(!s.request(f,true));const auto initial=boosterWorldPose(f);auto upper=f.p;double upperFuel=f.fuel,total=f.booster.fuel+s.stock;
 s.update(f,1.,false);assert(s.elapsed==0&&std::abs(f.booster.fuel-(total-s.stock))<1e-6);bool lowering=false;double prior=initial.centerY;
 for(int i=0;i<10000&&s.busy();++i){s.update(f,.1,true);auto q=boosterWorldPose(f);assert(std::abs(q.centerY-prior)<.051);prior=q.centerY;assert(q.secured&&q.centerY>=boosterDeckHeight+boosterBodyHeight/2-.001&&std::abs(f.booster.fuel+s.stock-total)<1e-5&&norm(f.p-upper)==0&&f.fuel==upperFuel);lowering|=s.phase==BoosterService::Lowering;++samples;}
 assert(s.ready(f)&&s.completed==1&&f.booster.state==StageRecovery::Landed&&!f.booster.tower&&lowering==(id==reusableStarship));assert(std::abs(prior-12.)<.001);
 TerminalService u;assert(!componentsServiced(f,u,s));assert(u.request(f,true));for(int i=0;i<30000&&u.busy();++i)u.update(f,true,.25);assert(componentsServiced(f,u,s));
 // Ready remains component-only: no stage reset, no ascent, no extra fuel.
 assert(f.landed&&f.returning&&f.separated&&f.stage==1);
 BoosterService poor;poor.stock=1.;f.booster.fuel-=10.;assert(poor.request(f,true));for(int i=0;i<1000&&poor.busy();++i)poor.update(f,.25,true);assert(poor.phase==BoosterService::SupplyRequired&&poor.stock==0&&!poor.ready(f));poor.clearMission();assert(poor.stock==0&&poor.phase==BoosterService::Idle);
 BoosterService broken;assert(broken.request(f,true));f.booster.state=StageRecovery::Failed;broken.update(f,.25,true);assert(broken.phase==BoosterService::Interrupted);
 std::cout<<vehicles[id].name<<" recovered, serviced, finite depot and assembly interlock passed\n";
 }planet::chart::Catalogue c;c.reset();c.addInfrastructure();assert(recoveryLand(boosterLandingSite.x-25.,boosterLandingSite.z));for(auto name:{"Booster Service Access","Aerospace Booster Recovery Complex","Starship Crew Capture Tower","East Coastal Spacecraft Receiving Bay"}){auto hits=c.search(name);assert(!hits.empty()&&hits.front().name==name&&hits.front().local);}std::cout<<samples<<" service movement and conservation checks\n";
}
