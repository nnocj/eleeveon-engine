#include "eleeveon/engine/SpeedometerModel.hpp"
#include "eleeveon/engine/VehiclePhysics.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace eleeveon::engine;
int main(){
 VehiclePhysics car;car.speed=-10;SpeedReading road{SpeedReference::Road,car.speed,160,true};assert(std::abs(speedValue(road)-36)<1e-8);assert(road.reverse);assert(speedDialMaximum(road)==200);
 assert(std::abs(speedValue({SpeedReference::Air,100,500})-360)<1e-8);
 assert(std::abs(speedValue({SpeedReference::Water,1852./3600.,20})-1)<1e-8);
 assert(std::abs(speedValue({SpeedReference::Ferry,vesselSpecs[2].speed,10})-4*3600./1852.)<1e-8);
 assert(speedValue({SpeedReference::Orbit,7800,10})==7.8);
 assert(speedValue({SpeedReference::Transfer,30000,10})==30);
 assert(speedValue({SpeedReference::Docking,.5,2})==.5);
 assert(speedDialMaximum({SpeedReference::Transfer,30000,10})>=30);
 assert(speedValue({SpeedReference::Road,std::numeric_limits<double>::infinity(),160})==0);
 assert(speedValue({SpeedReference::Orbit,7800,10,false,false})==0);
 SpeedometerLayout l;l.move(900,-100,600,200);assert(l.x==1&&l.y==0);l.move(300,100,600,200);assert(l.x==.5f&&l.y==.5f);l.visible=false;l.enabled=false;
 const char* file="z12-speedometer-test.cfg";assert(l.save(file));SpeedometerLayout copy;assert(copy.load(file));assert(copy.x==l.x&&copy.y==l.y&&!copy.visible&&!copy.enabled);
 {std::ofstream f(file);f<<"ZEVOTU_SPEEDOMETER_1 -1 0 1\n";}assert(!copy.load(file));assert(!copy.visible&&copy.x==.5f);std::remove(file);
}
