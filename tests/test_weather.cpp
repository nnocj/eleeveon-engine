#include "eleeveon/engine/WeatherSystem.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){auto a=weatherEffects(false,false,false),b=weatherEffects(false,true,true);assert(a.transmission>b.transmission&&b.wetness==1);assert(visibility(100,b.fog)<visibility(10,b.fog));assert(headlightContribution(0,10,0)>0);assert(headlightContribution(0,-10,0)==0);assert(windOffset(1,2,0,3,1)==0);assert(std::abs(waveHeight(1,2,3,1))<=.17f);}
