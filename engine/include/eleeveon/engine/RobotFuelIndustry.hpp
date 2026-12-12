#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace eleeveon::engine::space {
// Aggregated industrial simulation. One site per orbital service region; gas
// giants are supplied by robotic facilities on nearby solid satellites.
// Units: kg, simulated days. Feedstock represents a usable mixture of ice,
// carbon-bearing material and other reactants, not a claim of local chemistry.
struct RobotFuelSite {
 static constexpr double depotCapacity=500000., surfaceCapacity=200000.;
 static constexpr double rawCapacity=160000., refinedCapacity=120000., cargoCapacity=60000., yield=.65;
 double reserve=40000000., raw=0., refined=0., cargo=0., waste=0.;
 double mined=0., produced=0., delivered=0., surfaceDelivered=0.;
 unsigned robots=0;
 bool satellite=false;
 double miningPerDay()const{return robots*2500.;}
 double refiningPerDay()const{return robots*1800.;}
 const char* location()const{return satellite?"Robotic satellite mines":"Robotic surface mines";}
 // Reverse order prevents a freshly mined batch from arriving in orbit on the
 // same day. Cargo holds in orbit until the depot has room; no fuel discarded.
 bool day(double& orbital,double* surface=nullptr){
  double landed=std::min(cargo,std::max(0.,depotCapacity-orbital));
  cargo-=landed;orbital+=landed;delivered+=landed;
  double surfaceMove=surface?std::min({refined,std::max(0.,surfaceCapacity-*surface),cargoCapacity}):0.;
  if(surface){*surface+=surfaceMove;refined-=surfaceMove;surfaceDelivered+=surfaceMove;}
  double launch=std::min(refined,std::max(0.,cargoCapacity-cargo));
  refined-=launch;cargo+=launch;
  double process=std::min({raw,refiningPerDay(),std::max(0.,refinedCapacity-refined)/yield});
  double fuel=process*yield;raw-=process;refined+=fuel;produced+=fuel;waste+=process-fuel;
  double extract=std::min({reserve,miningPerDay(),std::max(0.,rawCapacity-raw)});
  reserve-=extract;raw+=extract;mined+=extract;
  return landed>0||surfaceMove>0||launch>0||process>0||extract>0;
 }
};
struct RobotFuelIndustry {
 std::array<RobotFuelSite,bodyCount> sites{};
 double surfaceStock=RobotFuelSite::surfaceCapacity;
 double partialDay=0.;
 double elapsedDays=0.;
 RobotFuelIndustry(){for(int i=0;i<bodyCount;++i){auto& s=sites[i];s.satellite=!celestial[i].solid;s.robots=i==homeBody?40u:i==moonBody?24u:s.satellite?16u:20u;}}
 // Time can jump by years during a transfer. Once all sites are blocked/full
 // or exhausted, further whole days cannot change state without withdrawals.
 void advance(double days,std::array<double,bodyCount>& orbital){
  if(!std::isfinite(days)||days<=0)return;
  double total=partialDay+days;if(!std::isfinite(total))return;
  double whole=std::floor(total);partialDay=total-whole;elapsedDays+=days;
  while(whole>=1.){
   bool changed=false;
   for(int i=0;i<bodyCount;++i){bool moved=sites[i].day(orbital[i],i==moonBody?&surfaceStock:nullptr);changed=changed||moved;}
   if(!changed)break;
   whole-=1.;
  }
 }
};
}
