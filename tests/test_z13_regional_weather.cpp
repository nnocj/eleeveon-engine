#include "eleeveon/engine/RegionalWeather.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
int main(){using namespace weather;int n=0;bool seen[7]={};double year=global::yearSeconds();
 for(int day=0;day<434;day+=3)for(int lat=-90;lat<=90;lat+=15)for(int lon=-180;lon<180;lon+=30){Geo g{lat*pi/180,lon*pi/180,0};g.alt=geography(g).elevation;auto w=at(g,day*86400.+43200);assert(std::isfinite(w.temperature)&&w.temperature>=180&&w.temperature<=340);assert(w.cloud>=0&&w.cloud<=1&&w.precipitation>=0&&w.precipitation<=1);assert(w.visibility>=350&&w.visibility<=45000);assert(w.localHour>=0&&w.localHour<24);assert(w.daylight>=0&&w.daylight<=1);assert(w.snowPotential==0||w.wetness==0);seen[int(w.condition)]=true;++n;}
 for(int day=0;day<434;day+=7){auto a=at({.4,pi,0},day*86400.),b=at({.4,-pi,0},day*86400.);assert(std::abs(a.temperature-b.temperature)<1e-8);assert(std::abs(a.cloud-b.cloud)<1e-8);assert(std::abs(a.daylight-b.daylight)<1e-8);}
 assert(at({pi/2,0,0},year/4).solarAngle>0);assert(at({-pi/2,0,0},year/4).solarAngle<0);assert(at({pi/2,0,0},year*3/4).solarAngle<0);
 auto ground=at({0,0,0},43200),air=at({0,0,3000},43200);assert(ground.temperature>air.temperature+18);assert(ground.daylight>.9);assert(at({0,0,0},0).daylight<.1);
 assert(seen[int(Condition::Rain)]&&seen[int(Condition::Snow)]&&seen[int(Condition::Clear)]);assert(std::string(space::stellarName)=="Hunu");std::cout<<n<<" regional weather samples\n";}
