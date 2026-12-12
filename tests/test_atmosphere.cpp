#include "eleeveon/engine/Atmosphere.hpp"
#include <cassert>
#include <cmath>
int main(){using namespace eleeveon::engine;assert(std::abs(sunDirection(360).y)<.001f);assert(sunDirection(720).y>.99f);assert(sunDirection(0).y<-.99f);assert(sunDirection(1440).y<-.99f);assert(ambientLight(0)<ambientLight(1));}
