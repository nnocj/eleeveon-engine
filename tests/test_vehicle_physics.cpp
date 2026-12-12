#include "eleeveon/engine/VehiclePhysics.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){VehiclePhysics v; for(int i=0;i<300;++i)v.step(.02f,{1,0,0,false}); assert(v.speed>10&&v.z>20); for(int i=0;i<300;++i)v.step(.02f,{0,1,0,false});assert(v.speed==0); for(int i=0;i<200;++i)v.step(.02f,{1,0,0,true});assert(v.speed<0&&v.speed>=-8); VehiclePhysics a,b;for(int i=0;i<200;++i){a.step(.02f,{1,0,0,false});b.step(.02f,{1,0,0,false},.1f);}assert(a.speed>b.speed);for(int i=0;i<100;++i)a.step(.02f,{1,0,1,false});assert(a.x>0);float x=a.x;a.step(0,{1,0,0,false});assert(a.x==x);}
