#include "eleeveon/input/TiltSteering.hpp"
#include <cassert>
#include <limits>
#include <iostream>
int main(){using namespace eleeveon::input;TiltSteering t;assert(t.sample(2)==0);assert(t.sample(2.1f)==0);float value=0;for(int i=0;i<100;++i)value=t.sample(7);assert(value>.9f);assert(steer(-1,true,value)==-1);assert(steer(0,true,value)==0);assert(steer(0,false,value)>.9f);t.reset();assert(t.sample(-3)==0);for(int i=0;i<100;++i)value=t.sample(-8);assert(value<-.9f);assert(t.sample(std::numeric_limits<float>::quiet_NaN())==0);std::cout<<"Tilt calibration, dead zone, direction, filtering and touch override passed\n";}
