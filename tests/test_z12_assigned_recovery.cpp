#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
static void returnMission(Flight& f){
 const auto profile=f.activeRecoveryMode();const auto site=f.destination();const double initialFuel=f.fuel;
 assert(f.startReturn());assert(f.deorbit.valid&&f.deorbit.fuel<initialFuel);
 bool burn=false,landingBurn=false,chute=false,entered=false;
 for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i){auto prev=f.p;double before=f.fuel;f.step(.02);assert(norm(f.p-prev)<300.);assert(f.fuel<=before+1e-7&&f.fuel>=0);burn|=f.activeFlow()>0;landingBurn|=!f.orbit&&f.poweredRecovery()&&f.activeFlow()>0;chute|=f.chute;entered|=!f.orbit&&f.altitude()<85000;}
 assert(f.landed&&!f.failed&&entered&&burn&&f.fuel<initialFuel&&f.fuel>0);assert(f.activeFlow()==0);
 assert(recoverySiteContact(f.planet,f.p,f.time,profile));assert(f.touchdownSpeed<=f.recoveryProfile().touchdownLimit);assert(f.poweredRecovery()?landingBurn&&!chute:chute&&!landingBurn);
 auto q=surfaceFlightPosition(f.planet,f.p,f.time);assert(std::abs(q.y-recoveryGround(q.x,q.z))<.01);
 std::cout<<vehicles[f.vehicle].name<<" -> "<<site.name<<" | miss "<<recoveryRange(f.planet,f.p,f.time,site)<<" m | touchdown "<<f.touchdownSpeed<<" m/s | fuel "<<f.fuel<<" kg\n";
}
int main(){
 assert(recoveryLand(verticalCrewPad.x,verticalCrewPad.z));assert(recoveryLand(capsuleLandField.x,capsuleLandField.z));assert(!recoveryLand(capsuleOceanZone.x,capsuleOceanZone.z));
 assert(!recoverySiteContact(Planet{},position(Planet{},atlasToGeo(Planet{},100000,2000)),0,RecoveryMode::VerticalPad));
 for(int k:{0,2,3,4,5,6}){Flight f;assert(f.selectVehicle(k));f.p=position(f.planet,atlasToGeo(f.planet,3100,1600,5));f.v=rotatingAirVelocity(f.planet,f.p);f.launched=f.automatic=true;
 for(int i=0;i<120000&&!f.orbit&&!f.failed&&f.automatic;++i)f.step(.02);assert(f.orbit&&!f.failed);returnMission(f);assert(f.booster.state==(f.booster.tower?StageRecovery::Captured:StageRecovery::Landed));}
 // A different orbital phase / date and insufficient fuel must not start a doomed burn.
 for(int k:{0,3,4,6}){Flight f;f.selectVehicle(k);f.stage=1;f.launched=f.orbit=true;f.dry=f.stageSpec(1).dry+vehicles[k].payload;f.fuel=1;f.time=1500;double r=f.planet.radius+200000,c=circularSpeed(f.planet,200000);f.p={r*std::cos(2.),0,r*std::sin(2.)};f.v={-c*std::sin(2.),0,c*std::cos(2.)};auto p=f.p,v=f.v;assert(!f.startReturn()&&!f.returning&&f.orbit&&f.fuel==1&&norm(f.p-p)==0&&norm(f.v-v)==0);}
}
