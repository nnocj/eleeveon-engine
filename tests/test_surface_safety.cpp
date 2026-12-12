#include "eleeveon/engine/SurfaceSafety.hpp"
#include <cassert>
#include <limits>
using namespace eleeveon::engine;
int main(){std::vector<Coast> c{{{0,0},{100,0},{100,100},{60,100},{60,40},{40,40},{40,100},{0,100}}};assert(landFootprint({20,20},5,5,c));assert(!landFootprint({50,70},2,2,c));assert(!landFootprint({50,30},15,15,c));assert(!landFootprint({5,5},5,5,c));assert(validSavedPosition({12780,13500}));assert(!validSavedPosition({0,0}));assert(!validSavedPosition({std::numeric_limits<float>::quiet_NaN(),100}));}
