#include "eleeveon/engine/CabinState.hpp"
#include <cassert>
int main(){eleeveon::engine::space::CabinState c;c.toggle();c.move(.1f,1,0);assert(c.z>-1.5f);c.move(.1f,0,1);assert(c.x>0);for(int i=0;i<100;i++)c.move(.1f,1,1);assert(c.x<=.48f&&c.z<=1.f);c.look(10,10);assert(c.pitch<=1.4f&&std::abs(c.yaw)<=3.142f);c.toggle();assert(c.x==0&&c.z==-1.5f);}
