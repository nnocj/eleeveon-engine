#include "eleeveon/engine/WeatherHazards.hpp"
#include "eleeveon/engine/VehicleController.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
int main(){using namespace weather;
 Snapshot cold{};cold.temperature=265;cold.snowPotential=1;GroundCover snow;for(int i=0;i<12;++i)snow.step(cold,1);assert(snow.snowDepthM()>.4&&snow.traction()<.7);
 Snapshot warm{};warm.temperature=290;warm.daylight=1;for(int i=0;i<24;++i)snow.step(warm,1);assert(snow.snowMm==0&&snow.iceMm==0&&snow.traction()>.95);
 Snapshot rain{};rain.temperature=285;rain.wetness=1;GroundCover wet;wet.step(rain,1);assert(wet.waterMm>0&&wet.traction()<1);
 cold.snowPotential=0;wet.step(cold,1);assert(wet.iceMm>0&&wet.traction()<.7);
 VehiclePhysics dry,slip;dry.speed=slip.speed=25;for(int i=0;i<100;++i){dry.step(.02f,{0,1,0,false});slip.step(.02f,{0,1,0,false},0,.57f);}assert(slip.speed>dry.speed&&slip.z>dry.z);
 VehiclePhysics a,b;a.speed=b.speed=25;a.step(.1,{0,0,1,false});b.step(.1,{0,0,1,false},0,.18f);assert(std::abs(b.heading)<std::abs(a.heading));
 int checks=0;for(int lat=-90;lat<=90;lat+=15)for(int lon=-180;lon<=180;lon+=30)for(int hour=0;hour<24;hour+=3){Geo g{lat*deg,lon*deg,geography({lat*deg,lon*deg,0}).elevation};double t=hour*3600.+123*86400.;auto w=at(g,t);auto sun=sunlight(g,t);assert(std::abs(norm(sun)-1)<1e-9);assert(std::abs(sun.y-std::sin(w.solarAngle))<1e-9);auto p=palette(w);for(auto v:{p.zenith,p.horizon})assert(v.r>=0&&v.r<=255&&v.g>=0&&v.g<=255&&v.b>=0&&v.b<=255);auto c=recentCover(g,t);assert(c.waterMm>=0&&c.snowMm>=0&&c.iceMm>=0&&c.traction()>=.18&&c.traction()<=1);++checks;}
 CoverCache cache;Geo g{0,0,0};cache.get(g,0);assert(cache.ready&&cache.epoch==0);cache.get(g,299);assert(cache.epoch==0);cache.get(g,300);assert(cache.epoch==300);
 std::cout<<checks<<" geographical weather, sunlight and cover checks; wet braking "<<dry.z<<" m vs "<<slip.z<<" m after 2s\n";
}
