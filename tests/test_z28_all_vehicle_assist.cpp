#include "eleeveon/engine/MissionFuelAssist.hpp"
#include "eleeveon/engine/DestinationAscent.hpp"
#include "eleeveon/engine/DestinationDescent.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::space;
int main(){for(int i=0;i<8;++i){Flight f; f.vehicle=i; f.stage=1;f.dry=f.stageSpec(1).dry+vehicles[i].payload;f.fuel=1;f.launched=true;f.orbit=true;double r=f.planet.radius+200000;f.p={r,0,0};f.v={0,0,std::sqrt(f.planet.mu()/r)};Transfer t;TransferExecution e;assert(provisionLunarMission(f,t,7));assert(e.begin(t,7,f,0));assert(!provisionLunarMission(f,t,7));e.step(t,f,e.waiting+t.duration+1);assert(e.captured);DestinationDescent d;assert(d.begin(7,f.fuel));for(int i=0;i<200000&&d.active;++i)d.step(.05,d.automaticThrottle());assert(d.landed);f.fuel=d.fuel;assert(!provisionLunarSurface(f,t,e,true,false));assert(provisionLunarSurface(f,t,e,true,true));DestinationAscent a;assert(a.begin(7,f,e.parking));for(int i=0;i<200000&&a.active();++i)a.step(.05,e.parking);assert(a.phase==DestinationAscent::Complete);f.fuel=a.fuel;assert(provisionLunarReturn(f,t,e));assert(e.beginReturn(t,f,0));e.step(t,f,e.waiting+t.duration+1);assert(e.finishReturn(t,f));assert(f.returning);std::cout<<i<<" Assisted lunar ascent and return capture passed; fuel "<<f.fuel<<" kg\n";}}
