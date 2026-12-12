#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){DestinationOrbit o;assert(!o.establish(-1,{},0));assert(o.establish(7,{1,0,0},0));auto p=o.p;double r=norm(p),v=norm(o.v);assert(o.energy()<0);o.step(pi*r/v);assert(norm(o.p+p)<.001);assert(std::abs(norm(o.p)-r)<.001);assert(std::abs(dot(o.p,o.v))<.01);Flight f;f.reset();f.orbit=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));e.step(t,f,t.duration);assert(e.parking.valid&&e.parking.body==7);assert(e.beginReturn(t,f,0));assert(!e.parking.valid);}
