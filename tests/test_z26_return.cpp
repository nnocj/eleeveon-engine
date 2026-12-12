#include "eleeveon/engine/TransferExecution.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f; f.orbit=true; f.launched=true; f.fuel=1000000; Transfer t; TransferExecution e; assert(t.begin(7,f)); t.active=false;t.arrived=true;e.captured=true;assert(e.beginReturn(t,f,0));assert(e.homeward&&t.destination==2&&t.startRadius>t.endRadius); e.step(t,f,t.duration+1);assert(t.arrived&&e.captured);}
