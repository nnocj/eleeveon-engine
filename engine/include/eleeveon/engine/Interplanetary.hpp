#pragma once
#include "Aerospace.hpp"
#include "CelestialScale.hpp"
namespace eleeveon::engine::space {
// Idealized transfer planning in astronomical SI units. No instantaneous relocation.
struct Transfer {
 bool active=false, arrived=false; int destination=2; double elapsed=0,duration=0,deltaV=0; double startRadius=0,endRadius=0,mu=0; int origin=2;
 bool begin(int target,const Flight& f){if(active||!f.orbit||f.docked||f.returning||f.failed||target==2||!validBody(target))return false; origin=2;destination=target;elapsed=0;arrived=false; if(target==7){startRadius=celestial[2].radius+std::max(200000.,f.altitude());endRadius=celestial[7].orbit;mu=6.67430e-11*celestial[2].mass;}else{startRadius=celestial[2].orbit;endRadius=celestial[target].orbit;mu=stellarMu;} double a=(startRadius+endRadius)/2;duration=pi*std::sqrt(a*a*a/mu);deltaV=std::abs(std::sqrt(mu*(2/startRadius-1/a))-std::sqrt(mu/startRadius))+std::abs(std::sqrt(mu/endRadius)-std::sqrt(mu*(2/endRadius-1/a)));active=true;return true;}
 void step(double dt){if(!active)return;if(dt>=duration-elapsed)elapsed=duration;else elapsed=std::min(duration,elapsed+std::max(0.,dt));if(elapsed>=duration){active=false;arrived=true;}}
 double progress()const{return duration>0?elapsed/duration:0;}
 double radius()const{double a=(startRadius+endRadius)/2,e=(endRadius-startRadius)/(endRadius+startRadius),m=pi*progress(),E=m;for(int i=0;i<12;++i)E-=(E-e*std::sin(E)-m)/(1-e*std::cos(E));return a*(1-e*std::cos(E));}
};
}
