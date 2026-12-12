#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "FacilityLayout.hpp"
namespace eleeveon::engine {
struct FlightNavPoint {float x=0,z=0;}; // metres
struct FlightNavigation {
 std::vector<FlightNavPoint> trail;
 FlightNavPoint departure{}, current{};
 bool airborne=false;
 void reset(float x,float z){trail.clear();departure=current={x,z};airborne=false;}
 void sample(float x,float z,bool grounded){current={x,z};if(!airborne&&grounded)return;if(!airborne){airborne=true;departure=current;trail.push_back(current);}if(std::hypot(x-trail.back().x,z-trail.back().z)>=25){if(trail.size()>=2048){for(size_t i=1;i<1024;++i)trail[i]=trail[i*2];trail.resize(1024);}trail.push_back(current);}}
 // Published runway centreline, south approach in map coordinates (+Z landing direction).
 FlightNavPoint approach()const{return {runwayX,runwayNorth-1400};}
 FlightNavPoint threshold()const{return {runwayX,runwayNorth};}
 FlightNavPoint rollout()const{return {runwayX,runwaySouth-20};}
};
}
