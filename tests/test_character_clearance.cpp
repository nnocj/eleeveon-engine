#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){assert(humanCollisionHeight(0)==4.2f);assert(humanCollisionHeight(1)<3.5f);assert(humanCollisionHeight(-1)==humanCollisionHeight(0));assert(humanCollisionHeight(2)==humanCollisionHeight(1));for(int i=0;i<100;++i){float c=i/100.f;assert(humanCollisionHeight(c)>=humanCollisionHeight(c+.01f));}}
