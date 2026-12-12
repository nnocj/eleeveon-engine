#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
#include <cmath>
#include <array>
namespace eleeveon::engine {
struct HydroGrid {
 double storage=800000, capacity=1000000, head=18, maxFlow=35, efficiency=.85;
 std::array<double,4> demandKW{{600,900,1200,300}}, deliveredKW{};
 std::array<bool,4> connected{{true,true,true,true}};
 double generatedKW=0, spillM3=0, flow=0;
 void step(double seconds,double inflow,double gate){
  if(!std::isfinite(seconds)||seconds<=0||!std::isfinite(inflow)||!std::isfinite(gate))return;
  storage=std::clamp(storage,0.,capacity); double available=storage+std::max(0.,inflow)*seconds;
  flow=std::min(maxFlow*std::clamp(gate,0.,1.),available/seconds);
  double remaining=available-flow*seconds; spillM3=std::max(0.,remaining-capacity);storage=std::clamp(remaining,0.,capacity);
  generatedKW=space::zevotuGravity*head*flow*efficiency; double total=0;for(unsigned i=0;i<4;++i)if(connected[i])total+=std::max(0.,demandKW[i]);
  double fraction=total>0?std::min(1.,generatedKW/total):0;for(unsigned i=0;i<4;++i)deliveredKW[i]=connected[i]?std::max(0.,demandKW[i])*fraction:0;
 }
};
}
