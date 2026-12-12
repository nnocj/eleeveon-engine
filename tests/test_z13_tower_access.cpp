#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/TowerAccess.hpp"
#include "eleeveon/engine/TerminalService.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;using namespace eleeveon::engine::space;
int main(){
 Flight f;assert(f.selectVehicle(reusableStarship));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;
 for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&f.separated&&!f.failed);assert(f.startReturn());
 for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i)f.step(.02);
 assert(f.crewCaptured&&TowerAccess::secured(f));
 TowerAccess t;assert(!t.prepare(f,[](double,double){return false;}));assert(t.phase==TowerAccess::Idle);
 assert(t.prepare(f,[](double x,double z){return recoveryLand(x,z);}));assert(t.phase==TowerAccess::Ready);assert(t.beginExit());auto p=f.p;double fuel=f.fuel;auto previous=t.passenger();
 for(int i=0;i<10000&&t.moving();++i){t.update(.02);auto q=t.passenger();assert(norm(q-previous)<.25);previous=q;}
 assert(t.phase==TowerAccess::Ground&&norm(t.passenger()-t.exit)<1e-8);assert(norm(f.p-p)==0&&f.fuel==fuel);assert(std::abs(t.exit.y-recoveryGround(t.exit.x,t.exit.z))<1e-8);
 TerminalService s;assert(!s.request(f,false));assert(s.request(f,true));double total=f.fuel+s.stock,booster=f.booster.fuel;
 for(int i=0;i<30000&&s.busy();++i)s.update(f,true,.1);
 assert(s.phase==TerminalService::Phase::Ready&&f.shield==1&&std::abs(f.fuel+s.stock-total)<1e-5&&f.booster.fuel==booster);assert(norm(f.p-p)==0);
 assert(t.beginBoard());previous=t.passenger();for(int i=0;i<10000&&t.moving();++i){t.update(.02);auto q=t.passenger();assert(norm(q-previous)<.25);previous=q;}
 assert(t.phase==TowerAccess::Ready&&norm(t.passenger()-t.hatch)<1e-8&&norm(f.p-p)==0);std::cout<<"Tower capture, exit, lift descent, finite servicing and reboarding passed\n";
}
