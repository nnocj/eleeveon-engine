#include "TransferExecution.hpp"
#include "MissionBriefing.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::space;
static void check(int destination,int warp,double dt){
 Flight f;f.reset();f.orbit=true;f.launched=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,destination,f,0));
 auto physical=t;auto original=e;auto reference=f;double expected=transferRealRemaining(t,e,warp),elapsed=0,sim=0;assert(expected>=transferCoastSeconds(warp));
 double previous=t.progress();while(t.active&&elapsed<expected+2){double before=transferRealRemaining(t,e,warp);sim+=advancePacedTransfer(t,e,f,dt,warp);elapsed+=dt;assert(t.progress()+1e-10>=previous);previous=t.progress();assert(transferRealRemaining(t,e,warp)<=before+1e-7);}
 assert(t.arrived&&e.captured&&!e.rejected);assert(std::abs(elapsed-expected)<=dt+1e-5);assert(std::abs(sim-(original.plan.wait+physical.duration))<1e-3);original.step(physical,reference,original.plan.wait+physical.duration+1.);assert(physical.arrived&&original.captured);assert(std::abs(f.fuel-reference.fuel)<1e-5);assert(norm(e.trajectory.position-original.trajectory.position)<.01);assert(norm(e.trajectory.velocity-original.trajectory.velocity)<.01);
 std::cout<<destination<<" "<<transferPaceName(warp)<<" "<<elapsed<<" s\n";
}
int main(){
 for(int destination:{0,1,3,4,5,6,7})for(int warp:{1,5,20})check(destination,warp,.25);
 check(7,5,1./60.);
 // The pacing-only matrix above deliberately uses synthetic fuel. The end-to-end
 // recovery scenario must use a physically configured upper stage in orbit.
 Flight f;f.reset();f.stage=1;f.dry=f.stageSpec(1).dry+vehicles[f.vehicle].payload;f.fuel=f.stageSpec(1).propellant;f.orbit=true;f.launched=true;f.throttle=0;double r=f.planet.radius+200000.;f.p={r,0,0};f.v={0,0,circularSpeed(f.planet,200000.)};Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));advancePacedTransfer(t,e,f,.1,5);double p=t.progress(),fuel=f.fuel;assert(transferRealRemaining(t,e,20)<transferRealRemaining(t,e,5));assert(t.progress()==p&&f.fuel==fuel);assert(transferEasedProgress(.01)<.01);assert(transferEasedProgress(.99)>.99);double start=transferClockRate(t,e,5);while(t.progress()<.5)advancePacedTransfer(t,e,f,.25,5);assert(transferClockRate(t,e,5)>start);assert(advancePacedTransfer(t,e,f,0,5)==0);
 // Return leg uses the same pacing, but never accelerates atmospheric entry.
 while(t.active)advancePacedTransfer(t,e,f,.25,20);assert(e.beginReturn(t,f,0));double expected=transferRealRemaining(t,e,20),elapsed=0;while(t.active&&elapsed<expected+1){advancePacedTransfer(t,e,f,.25,20);elapsed+=.25;}assert(t.arrived&&e.captured&&std::abs(elapsed-expected)<=.25+1e-5);auto endpoint=e.trajectory.position;double beforeRecovery=f.fuel;assert(e.finishReturn(t,f));assert(f.returning&&!t.active&&!t.arrived);assert(norm(f.p-endpoint)<.01);assert(std::abs(f.periapsis()-200000.)<.01);assert(f.deorbit.valid&&f.fuel==beforeRecovery);
 for(int i=0;i<1800000&&f.returning&&!f.failed&&!f.landed;++i)f.step(.02);
 assert(f.landed&&!f.failed&&f.chute&&f.touchdownSpeed<8);assert(f.fuel>=0&&f.fuel<beforeRecovery);assert(recoverySiteContact(f.planet,f.p,f.time,f.activeRecoveryMode()));
 TransferMilestones m;assert(m.update(true,false,0,false)==8);assert(m.update(true,false,0,true)==9);assert(m.update(true,false,.5,true)==11);assert(m.update(true,false,.51,true)==-1);m.update(false,false,0,false);assert(m.update(true,true,.25,true)==16);
}
