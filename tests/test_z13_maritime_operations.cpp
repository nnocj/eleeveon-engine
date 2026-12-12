#include "eleeveon/engine/MaritimeOperations.hpp"
#include "eleeveon/engine/GlobalNavigation.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;using namespace marine;
int main(){chart::Catalogue cat;cat.reset();cat.addInfrastructure();int routes=0,steps=0;for(auto k:{VehicleProfile::Passenger,VehicleProfile::Cargo,VehicleProfile::Fishing}){Vehicle v;assert(v.begin(portBerth(0),k));CoastalRoute r;double previousEnergy=v.batteryKWh;for(int leg=0;leg<2;++leg){int dest=1-leg;assert(r.plan(v,dest));for(int n=0;n<25000&&r.active;++n){auto old=v.location;r.step(v,.1);++steps;assert(eleeveon::engine::global::distance(old,v.location)<2.);assert(waterClear(v.location,k,v.elapsed));assert(v.batteryKWh<=previousEnergy+1e-9);previousEnergy=v.batteryKWh;}assert(r.moored&&eleeveon::engine::global::distance(v.location,portBerth(dest))<8&&v.speed==0);++routes;}}
 for(size_t i=0;i<ports.size();++i){auto a=cat.search(ports[i].name);assert(!a.empty()&&eleeveon::engine::global::distance(a[0].location,portBerth(i))<1e-8);}auto f=cat.search("fishing ground");assert(f.size()==1&&eleeveon::engine::global::distance(f[0].location,fishingGround())<1e-8);
 for(auto b:portBoxes()){auto g=geographic(Planet{},frame(Planet{},b.origin).global(b.centre));assert(!obstacleClear(g));}
 Fishery fish;Vehicle boat;assert(boat.begin(fishingGround(),VehicleProfile::Fishing));assert(fish.deploy(boat));for(int i=0;i<20000;++i){fish.step(boat,.1);assert(std::abs(fish.stockKg+fish.holdKg+fish.landedKg-1800)<1e-7);}assert(fish.holdKg>239.99&&!fish.nets&&!fish.deploy(boat)&&!fish.unload(boat));
 // Move the actual boat back to port under its own power using the same autopilot.
 CoastalRoute home;home.waypoints={portApproach(0),portApproach(0),portBerth(0)};home.destination=0;home.active=true;for(int i=0;i<25000&&home.active;++i)home.step(boat,.1);assert(home.moored&&fish.unload(boat));assert(fish.holdKg==0&&fish.landedKg>239.99&&std::abs(fish.stockKg+fish.landedKg-1800)<1e-7);
 Vehicle bad;assert(bad.begin(deepStart,VehicleProfile::DeepSurvey));CoastalRoute blocked;assert(!blocked.plan(bad,1));assert(!fish.deploy(bad));std::cout<<routes<<" round-trip route legs; "<<steps<<" physical movement checks; GPS catalogue; 14 solid port objects; 240 kg finite catch and physical return/unload\n";}
