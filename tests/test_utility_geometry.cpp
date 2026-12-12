#include "eleeveon/engine/UtilityGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(utilityPole(false).height>utilityPole(true).height);assert(cableHeight(10,12,0,2)==10);assert(cableHeight(10,12,1,2)==12);assert(cableHeight(10,12,.5f,2)==9);assert(towerWidth(28,0)>towerWidth(28,1));}
