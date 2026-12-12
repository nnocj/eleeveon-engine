#include "eleeveon/engine/LivingLandscape.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(foliageColor(0).r!=foliageColor(1).r);assert(flowerColor(0).g!=flowerColor(1).g);auto p=circularFlight(10,20,50,30,0,5);assert(p.x==60&&p.y==30&&p.z==20);auto q=circularFlight(10,20,50,30,5,5);assert(std::abs(std::hypot(q.x-10,q.z-20)-50)<.001f);}
