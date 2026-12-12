#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.orbit=true;f.fuel=0;Transfer t;TransferExecution e;assert(!e.begin(t,7,f,0));assert(!t.active);f.fuel=1e9;double initial=f.fuel;assert(e.begin(t,7,f,0));assert(e.step(t,f,t.duration/2)>0);assert(e.departed&&!e.captured&&f.fuel<initial);double mid=f.fuel;assert(e.speed(t)>0);e.step(t,f,t.duration);assert(t.arrived&&e.captured&&f.fuel<mid);assert(std::abs(initial-f.fuel-e.plan.fuelRequired)<1e-5);assert(e.step(t,f,1)==0);}
