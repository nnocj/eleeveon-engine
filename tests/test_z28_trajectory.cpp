#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.orbit=true;f.launched=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));auto initial=e.trajectory.position;assert(std::abs(norm(initial)-t.startRadius)<.01);e.step(t,f,t.duration/2);assert(norm(e.trajectory.position-initial)>1e6);assert(norm(e.trajectory.velocity)>0);e.step(t,f,t.duration);assert(e.captured);auto end=e.trajectory.position;assert(e.beginReturn(t,f,0));assert(norm(e.trajectory.position-end)<.01);assert(e.trajectory.origin==7);e.step(t,f,t.duration);assert(e.captured);assert(std::abs(norm(e.trajectory.position)-t.endRadius)<.01);}
