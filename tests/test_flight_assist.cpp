#include "eleeveon/engine/FlightAssist.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){AircraftPhysics a;FlightAssist f;assert(!f.engage(a,{}));a.grounded=false;a.position.y=100;a.velocity={0,0,40};assert(f.engage(a,{}));f.adjustSpeed(100);assert(f.speed==65);f.adjustSpeed(-100);assert(f.speed==32);f.adjustSpeed(8);assert(f.speed==40);auto i=f.update(a,{}, {},true);assert(i.throttle>0&&i.throttle<=1);a.position.y=90;auto j=f.update(a,{}, {},true);assert(j.pitch>i.pitch);AircraftInput manual;manual.roll=.5;assert(f.update(a,{},manual,true).roll==.5&&!f.active);assert(f.engage(a,{}));f.update(a,{}, {},false);assert(!f.active);}
