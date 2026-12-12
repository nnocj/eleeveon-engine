#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
#include <cmath>
#include <limits>
using namespace eleeveon::engine;
int main(){assert(safeCrouch(0,5)==0);assert(safeCrouch(.7f,5)==.7f);assert(safeCrouch(0,3)==1);assert(std::abs(humanCollisionHeight(safeCrouch(0,3.8f))-3.8f)<.001f);assert(safeCrouch(0,std::numeric_limits<float>::infinity())==0);}
