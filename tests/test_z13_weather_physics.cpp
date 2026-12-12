#include "eleeveon/engine/IntercontinentalDeparture.hpp"
#include "eleeveon/engine/MaritimeOperations.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine;
namespace ag=aviation_global;
int main(){
 // Projection-aware heading even when the map is rotated or panned.
 int arrows=0;for(double lat:{-1.4,-.5,0.,.5,1.4})for(double lon:{-3.13,0.,3.13})for(double rot:{-2.,0.,1.})for(double h:{0.,pi/2,pi,3*pi/2}){chart::Chart c;c.center={lat,lon,0};c.rotation=rot;auto a=chart::headingVector(c,c.center,h);assert(a.valid);assert(std::abs(a.x-std::sin(h+rot))<1e-6);assert(std::abs(a.y+std::cos(h+rot))<1e-6);++arrows;}
 weather::Snapshot storm{};storm.windEast=20;storm.precipitation=1;storm.wetness=1;assert(weather::seaWaveScale(storm)>1.8);assert(weather::walkingScale(storm)<1);assert(weather::windCrab(0,100,storm)<0);
 // Manual air motion must follow wind even with identical air-relative inputs.
 auto p=ag::plan(0,1,ag::Class::Passenger);assert(p.valid);ag::Flight calm,wind;assert(calm.begin(p));wind=calm;calm.automatic=wind.automatic=false;wind.regionalWeather=true;wind.weatherEpoch=43200;
 auto w=weather::at(wind.location,wind.weatherEpoch);calm.step(1);wind.step(1);assert(std::abs(calm.speed-wind.speed)<1e-8);assert(std::abs(calm.fuel-wind.fuel)<1e-8);assert(std::abs(global::distance(calm.location,wind.location)-std::hypot(w.windEast,w.windNorth))<.01);
 int journeys=0;for(auto service:ag::services){auto q=ag::plan(service.from,service.to,service.type);ag::Flight f;ag::RunwayDeparture d;assert(d.begin(f,q));f.regionalWeather=true;f.weatherEpoch=service.departure;for(int i=0;i<200&&d.active();++i)d.step(f,30);assert(d.phase==ag::RunwayDeparture::Phase::Complete);for(int i=0;i<500&&f.airborne();++i)f.step(240);assert(f.state==ag::State::ArrivalHold);assert(f.remaining()<=1500);ag::RunwayArrival a;assert(a.begin(f));for(int i=0;i<1000&&a.active();++i)a.step(f,30);assert(a.phase==ag::RunwayArrival::Phase::Parked);assert(f.fuel>=f.reserveFuel());++journeys;}
 marine::Vehicle boat;assert(boat.begin(marine::portBerth(0),marine::VehicleProfile::Passenger));boat.regionalWeather=true;boat.weatherEpoch=43200;auto water=marine::sample(boat.location);auto flow=boat.current(water);assert(std::hypot(flow[0]-water.eastCurrent,flow[1]-water.northCurrent)>0);auto wave=marine::surfaceMotion(boat.location,water,boat.absoluteTime(),boat.waveScale());auto base=marine::surfaceMotion(boat.location,water,boat.absoluteTime());assert(std::abs(wave.tide-base.tide)<1e-9);assert(std::abs(wave.wave-base.wave*boat.waveScale())<1e-9);
 marine::CoastalRoute route;assert(route.plan(boat,1));int i=0;for(;i<60000&&route.active;++i)route.step(boat,.1);assert(route.moored);assert(boat.batteryKWh>0);assert(global::distance(boat.location,marine::portBerth(1))<8);std::cout<<arrows<<" heading projections, "<<journeys<<" weather-enabled gate-to-gate journeys, "<<i<<" coastal movement steps\n";
}
