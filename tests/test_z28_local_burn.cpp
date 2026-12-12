#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){double r=celestial[7].radius+200000.;assert(localEscapeDeltaV(7,r,0)>0);assert(localEscapeDeltaV(7,r,1000)>localEscapeDeltaV(7,r,0));assert(!std::isfinite(localEscapeDeltaV(-1,r,0)));Flight f;f.reset();f.orbit=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));auto raw=planTransfer(t,f,0);assert(std::abs(e.plan.arrival-localEscapeDeltaV(7,r,raw.arrival))<1e-8);assert(e.plan.departure==raw.departure);e.step(t,f,t.duration);assert(e.captured);assert(e.beginReturn(t,f,0));assert(e.plan.departure>0);e.step(t,f,t.duration);assert(e.captured);}
