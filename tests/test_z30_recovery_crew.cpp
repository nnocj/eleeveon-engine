#include "eleeveon/engine/RecoveryCrew.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine::space;RecoveryCrew c;c.start();assert(c.vehicleDistance()==48);for(int i=0;i<32;++i)c.update(.25);assert(c.vehicleDistance()==8);assert(!c.arrived());for(int i=0;i<16;++i)c.update(.25);assert(c.arrived());assert(c.personDistance()==3);c.start();assert(!c.arrived());}
