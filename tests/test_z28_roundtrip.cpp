#include "TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.orbit=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));auto b=e.roundTrip;assert(b.valid&&b.affordable&&b.inbound>0&&b.recovery>0&&b.reserve>0);assert(e.phase==TransferPhase::Waiting);e.step(t,f,t.duration/2);assert(e.phase==TransferPhase::Coast);e.step(t,f,t.duration);assert(e.phase==TransferPhase::Captured);Flight low=f;low.fuel=0;assert(!roundTripBudget(t,low,e.plan,0).affordable);assert(e.beginReturn(t,f,0));f.fuel=0;e.step(t,f,1);assert(e.phase==TransferPhase::Failed);}
