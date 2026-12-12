#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.p={0,0,f.planet.radius+200000};f.orbit=true;f.launched=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));e.step(t,f,t.duration);assert(e.beginReturn(t,f,0));e.step(t,f,t.duration);auto endpoint=e.trajectory.position;assert(e.finishReturn(t,f));assert(norm(f.p-endpoint)<.01);assert(std::abs(f.periapsis()-200000)<.01);assert(f.returning&&!t.arrived);}
