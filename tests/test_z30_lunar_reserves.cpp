#include "eleeveon/engine/DestinationDescent.hpp"
#include "eleeveon/engine/DestinationAscent.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.stage=1;f.dry=1000;f.fuel=50000;DestinationOrbit o;assert(o.establish(7,{1,0,0},0));DestinationDescent d;assert(d.begin(o,f));assert(!d.reserveForDeparture(50000,1));assert(d.reserveForDeparture(15000,5000));assert(d.fuel==30000&&d.dry==21000);d.step(.05,1);assert(d.fuel<30000&&d.ascentReserve==15000&&d.returnReserve==5000);Flight a;a.stage=1;a.dry=3600;a.fuel=15000;DestinationAscent x;assert(x.begin(7,a,o));for(int i=0;i<200000&&x.active();++i)x.step(.05,o);assert(x.phase==DestinationAscent::Complete&&x.fuel<x.initialFuel&&o.valid);}
