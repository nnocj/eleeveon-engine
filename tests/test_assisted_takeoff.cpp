#include "eleeveon/engine/AircraftPhysics.hpp"
#include <cstdio>
#include <cstdlib>
#define assert(x) do { if(!(x)) std::abort(); } while(0)
using namespace eleeveon::engine;
int main(){for(double wind:{0.,1.8,6.6,12.}){AircraftPhysics a;AircraftAir air{{wind*.717,0,wind*.697},0};AircraftInput i{1,0,0,0,0,.5};i.assisted=true;double lift=-1;for(int n=0;n<72000;n++){a.step(1./120,i,air);if(!a.grounded&&lift<0){lift=a.position.z;printf("wind %.1f liftoff %.1fm speed %.1f\n",wind,lift,a.telemetry.airspeed);}if(n%12000==0)printf("t %d alt %.1f speed %.1f bank %.2f vs %.1f\n",n/120,a.position.y,a.telemetry.airspeed,a.roll(),a.velocity.y);assert(!a.damaged); }assert(lift>0&&lift<750);assert(a.position.y>500);assert(!a.telemetry.stalled);}}
