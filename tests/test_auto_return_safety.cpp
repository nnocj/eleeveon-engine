#include "eleeveon/engine/AutoReturn.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){AircraftPhysics a; a.grounded=false; a.position={runwayX,150,runwayNorth-1800}; a.velocity={0,0,20}; AutoReturn r; r.start(a,0); r.phase=AutoReturn::Final; auto i=r.update(a,{},0,90); assert(r.phase==AutoReturn::Return); assert(i.throttle==1&&i.climbTarget<0&&i.bankTarget==0); assert(r.cruise>=190); a.damaged=true; r.update(a,{},0,0); assert(r.phase==AutoReturn::Abort); a.damaged=false; a.grounded=true; a.position={runwayX,1.2,runwayNorth+100}; a.velocity={0,0,10}; r.phase=AutoReturn::Final; i=r.update(a,{},0,0); assert(r.phase==AutoReturn::Rollout&&i.brake==1);}
