#include "eleeveon/engine/Cinematic.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(cinematicShot(0).fade==0);assert(cinematicShot(2).fade==1);assert(cinematicShot(10).x==13500);assert(cinematicShot(20).x==cinematicShot(0).x);assert(cinematicShot(-1).fade==0);}
