#include "eleeveon/engine/CabinState.hpp"
#include <cassert>
int main(){eleeveon::engine::space::CabinState c;assert(!c.active);c.toggle();assert(c.active);for(int i=0;i<100;i++)c.turn(.1f,1);assert(c.yaw==1.2f);c.toggle();assert(!c.active&&c.yaw==0);}
