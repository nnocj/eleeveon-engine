#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eleeveon/engine/TerminalService.hpp"
#include "eleeveon/engine/RecoveryInteraction.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;using namespace eleeveon::engine::space;
int main(){for(int id:{2,3,4,6}){Flight f;assert(f.selectVehicle(id));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&f.startReturn());for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i)f.step(.02);assert(f.landed&&!f.failed);auto q=surfaceFlightPosition(f.planet,f.p,f.time);auto exit=safeRecoveryExit(q,f.landed,f.failed,false,f.groundHeading,[](Point2 p){return landFootprint(p,8,8,worldCoasts());});assert(exit);auto pos=f.p;auto booster=f.booster.fuel;TerminalService s;assert(!s.request(f,false));assert(s.request(f,true));double total=f.fuel+s.stock;const bool enough=total>=f.stageSpec(1).propellant;for(int i=0;i<30000&&s.busy();++i)s.update(f,true,.25);assert(s.phase==(enough?TerminalService::Phase::Ready:TerminalService::Phase::SupplyRequired));assert(enough?std::abs(f.fuel-f.stageSpec(1).propellant)<1e-5:s.stock==0&&f.fuel<f.stageSpec(1).propellant);assert(norm(f.p-pos)==0&&f.booster.fuel==booster&&std::abs(f.fuel+s.stock-total)<1e-5);std::cout<<vehicles[id].name<<(enough?": safe exit and service complete\n":": safe exit and finite depot exhausted\n");}Flight ocean;ocean.selectVehicle(0);assert(!TerminalService::supported(ocean));}
