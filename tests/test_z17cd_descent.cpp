#include "eleeveon/engine/DestinationDescent.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){DestinationDescent d;assert(!d.begin(4,10000));assert(d.begin(7,10000));for(int i=0;i<20000&&d.active;++i)d.step(.05,d.automaticThrottle());assert(d.landed&&!d.failed);assert(d.appliedThrottle==0);assert(d.fuel<10000);DestinationDescent f;assert(f.begin(7,0));for(int i=0;i<20000&&f.active;++i)f.step(.05,1);assert(f.failed&&!f.landed);assert(f.appliedThrottle==0);}
