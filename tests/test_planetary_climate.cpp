#include "eleeveon/engine/PlanetaryClimate.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
int main(){Planet p; assert(!surfaceClimate({0,0,0}).ice);assert(surfaceClimate({pi/2,0,0}).ice);assert(surfaceClimate({-pi/2,0,0}).ice);int frozen=0,total=0; int biomes[8]={};for(int i=0;i<100;++i)for(int j=0;j<200;++j){Geo g{std::asin(-1.+(i+.5)*.02),-pi+(j+.5)*pi/100,0};auto c=surfaceClimate(g);assert(std::isfinite(c.temperature)&&c.elevation>=0);assert(c.iceThickness>=0&&c.crevasseDepth>=0&&c.crevasseDepth<=c.iceThickness); assert(c.ice || c.iceThickness==0); ++biomes[static_cast<int>(c.biome)]; frozen+=c.ice;++total;}double fraction=double(frozen)/total;assert(fraction>.24&&fraction<.26); for(int n:biomes) assert(n>0);assert(std::abs(solarDeclination(p,pi/2)-p.axialTilt)<1e-12);assert(std::abs(solarElevation(p,{0,0,0},0,0)-pi/2)<1e-12);std::cout<<"Ice fraction: "<<fraction<<"\n";}
