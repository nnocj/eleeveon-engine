#include "eleeveon/engine/AirportBilingual.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){AirportBilingualScheduler s;assert(s.update(850,true,false)==0);assert(s.update(851,true,true)==-1);assert(s.update(855,true,false)==8);assert(s.update(856,true,false)==-1);assert(s.update(890,true,false)==1);assert(s.update(891,false,false)==-1);assert(s.update(892,true,false)==-1);assert(s.update(900,true,false)==2);assert(s.update(911,true,false)==-1);assert(s.update(1300,true,false)==4);assert(s.update(1305,true,false)==12);}
