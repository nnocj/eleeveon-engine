#include "eleeveon/engine/InlandWater.hpp"
#include <cassert>
#include <limits>
int main(){using namespace eleeveon::engine;for(float z=30200;z<34000;z+=25){for(float t=0;t<10;t+=.5f){auto r=riverRipple(z,t);assert(r>=0&&r<=1);assert(riverFoam(0,z,t)==0);assert(std::abs(r-riverRipple(z-8,t+1))<.001f);}}for(float z=30500;z<33700;z+=25){float x=14600+850*std::sin((z-30000)/1700);auto w=inlandWater(x,z);assert(w.depth>0&&w.depth<=2.2f);assert(w.currentZ<0);assert(std::hypot(w.currentX,w.currentZ)<=.801f);assert(inlandWater(x+500,z).depth==0);assert(inlandWater(x,z+25).surface>=0);}assert(inlandWater(14600,30200).depth==0);assert(inlandWater(14600,34000).depth==0);assert(inlandWater(std::numeric_limits<float>::quiet_NaN(),32000).depth==0);}
