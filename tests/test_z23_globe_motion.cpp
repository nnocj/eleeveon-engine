#include "eleeveon/engine/GlobeMotion.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine::space;
int main(){assert(globeSpin(0,86400)==0);assert(std::abs(globeSpin(21600,86400)-globeTau/4)<1e-12);assert(std::abs(globeSpin(86400,86400))<1e-12);assert(std::abs(globeBodyLongitude(globeTau/4,21600,86400))<1e-12);assert(globeSpin(10,0)==0);}
