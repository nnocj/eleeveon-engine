#include "eleeveon/engine/SurfaceExploration.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Astronaut a;SurfaceExploration s;assert(!s.begin(4,a));assert(!s.begin(1,a));assert(a.equip(3));assert(s.begin(7,a));double o=a.oxygen;s.step(.05,1,0,true,a);assert(s.y>s.height(s.x,s.z));assert(a.oxygen<o);for(int i=0;i<100;++i)s.step(.05,1,0,false,a);assert(s.grounded);assert(!s.leave());for(int i=0;i<100;++i)s.step(.05,-1,0,false,a);assert(s.leave());assert(!s.active);}
