#include "eleeveon/engine/LocalFlightPacing.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(localFlightRate(0,20)==20);assert(localFlightRate(1000,20)==28);double sum=0;auto t=advanceLocalFlight(.05,28,[&](double h){assert(h<=.05);sum+=h;return true;});assert(std::abs(t-1.4)<1e-8);assert(std::abs(sum-t)<1e-8);int n=0;t=advanceLocalFlight(.05,28,[&](double){return n++<2;});assert(std::abs(t-.1)<1e-8);}
