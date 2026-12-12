#pragma once
#include <algorithm>
#include <cmath>
#include <string>
namespace eleeveon::engine {
// Advisory estimates only; no influence on the flight controller or safety caps.
struct CivilArrivalEstimate {
 bool valid=false,realValid=false;
 double gameSeconds=0,realSeconds=0;
 static CivilArrivalEstimate calculate(double distance,double groundSpeed,int activeRate,bool landing=false,double descentDistance=0.,double approachSpeed=45.,double finalSpeed=34.,double touchdownTravel=120.){
  CivilArrivalEstimate out;
  if(!std::isfinite(distance)||!std::isfinite(groundSpeed)||distance<0||groundSpeed<5.)return out;
  if(landing&&(!std::isfinite(descentDistance)||!std::isfinite(approachSpeed)||!std::isfinite(finalSpeed)||approachSpeed<5||finalSpeed<5))return out;
  out.valid=true;out.realValid=activeRate>0;
  auto add=[&](double metres,double speed,int cap){double t=metres/speed;out.gameSeconds+=t;if(out.realValid)out.realSeconds+=t/std::min(activeRate,cap);};
  if(!landing){add(distance,groundSpeed,960);return out;}
  // Estimate to runway threshold; model slower approach speeds and normal-speed final.
  // A small flare allowance represents travel past the threshold to touchdown.
  const double final=std::min(distance,1600.);
  const double align=std::min(distance-final,4900.);
  const double descend=std::min(distance-final-align,std::max(0.,descentDistance-6500.));
  const double cruise=std::max(0.,distance-final-align-descend);
  add(cruise,groundSpeed,960);
  add(descend,std::min(groundSpeed,approachSpeed),64);
  add(align,std::min(groundSpeed,approachSpeed),8);
  add(final,std::min(groundSpeed,finalSpeed),1);
  add(std::max(0.,touchdownTravel),std::min(groundSpeed,finalSpeed),1);
  return out;
 }
 static std::string duration(double seconds){
  if(!std::isfinite(seconds)||seconds<0.)return "--";
  if(seconds>=86400.*1000.)return "1000d+";
  auto s=static_cast<long long>(std::ceil(seconds));
  if(s>=86400)return std::to_string(s/86400)+"d "+std::to_string((s%86400)/3600)+"h";
  if(s>=3600)return std::to_string(s/3600)+"h "+std::to_string((s%3600)/60)+"m";
  if(s>=60)return std::to_string(s/60)+"m "+std::to_string(s%60)+"s";
  return std::to_string(s)+"s";
 }
};
}
