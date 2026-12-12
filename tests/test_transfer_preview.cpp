#include "Interplanetary.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();Transfer t;assert(!t.begin(7,f));f.orbit=true;f.p={165000,0,0};for(int i=0;i<bodyCount;i++){if(i==2)continue;t={};assert(t.begin(i,f));assert(std::abs(t.radius()-t.startRadius)<1);t.step(t.duration);assert(t.arrived&&!t.active);assert(std::abs(t.radius()-t.endRadius)<1);}}
