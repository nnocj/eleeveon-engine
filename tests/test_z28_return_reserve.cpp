#include "eleeveon/engine/TransferExecution.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::space;
int main(){Flight f; f.stage=1; f.dry=3600; f.fuel=45000; f.launched=true; f.orbit=true; double r=f.planet.radius+200000.; f.p={r,0,0}; f.v={0,0,std::sqrt(f.planet.mu()/r)}; Transfer t; TransferExecution e; assert(e.begin(t,7,f,0)); e.step(t,f,e.waiting+t.duration+1); assert(t.arrived&&e.captured); auto before=f.fuel; f.fuel=1; assert(!e.beginReturn(t,f,0)); assert(t.arrived&&f.fuel==1); f.fuel=before; assert(e.beginReturn(t,f,0)); e.step(t,f,e.waiting+t.duration+1); assert(e.captured); assert(e.finishReturn(t,f)); assert(f.returning&&!t.arrived&&!t.active); assert(f.fuel>0); std::cout<<"Return capture and deorbit reserve passed; fuel "<<f.fuel<<" kg\n";}
