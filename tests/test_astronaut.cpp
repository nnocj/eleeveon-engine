#include "eleeveon/engine/Astronaut.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Astronaut a;assert(a.equip(0));assert(!a.exit(true));assert(a.equip(2));assert(!a.exit(false));assert(a.exit(true));assert(!a.equip(1));a.step(.1,1,0);assert(a.vx>0&&a.oxygen<21600&&a.propellant<60);assert(a.board());assert(a.exit(true));a.x=4;assert(!a.board());a.oxygen=.01;a.step(.1,0,0);assert(a.emergency); Astronaut b;assert(b.exit(true));b.step(.1,0,0,1);assert(b.z>0&&b.vz>0);b.z=4;assert(!b.board());b.z=0;b.vz=1;assert(!b.board());b.vz=0;assert(b.board());assert(b.exit(true));assert(b.z==0&&b.vz==0);}
