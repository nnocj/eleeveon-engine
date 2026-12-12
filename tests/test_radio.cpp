#include "eleeveon/engine/Radio.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RadioClock r;assert(r.selected()==-1);r.tick(3);r.next();assert(r.selected()==0);assert(r.position(0)==3);r.tick(15);r.next();assert(r.selected()==1);assert(r.position(1)==2);for(int i=0;i<7;++i)r.next();assert(r.selected()==-1);r.tick(-1);assert(r.position(0)==2);}
