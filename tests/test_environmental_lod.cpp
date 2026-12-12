#include "eleeveon/engine/EnvironmentalLOD.hpp"
#include <cassert>
#include <limits>
using namespace eleeveon::engine;
int main(){assert(environmentalLOD(60,80)==EnvironmentalLOD::Detailed);assert(environmentalLOD(101,0)==EnvironmentalLOD::Simplified);assert(environmentalLOD(260,0)==EnvironmentalLOD::Simplified);assert(environmentalLOD(261,0)==EnvironmentalLOD::Hidden);assert(environmentalLOD(std::numeric_limits<float>::infinity(),0)==EnvironmentalLOD::Hidden);}
