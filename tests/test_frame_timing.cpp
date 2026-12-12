#include "eleeveon/engine/FrameTiming.hpp"
#include <cassert>
#include <limits>
using namespace eleeveon::engine;
int main(){for(int fps:{5,10,15,30,60}){float sum=0;for(int i=0;i<fps;++i)substeps(responsiveDelta(1.f/fps,.07f),.025f,[&](float dt){assert(dt<=.025001f);sum+=dt;});assert(std::abs(sum-1)<.0001f);}assert(responsiveDelta(5,.07f)==.25f);assert(responsiveDelta(std::numeric_limits<float>::quiet_NaN(),.07f)==0);}
