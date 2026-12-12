#pragma once
#include "Interplanetary.hpp"
#include "SurfaceSurvey.hpp"
namespace eleeveon::engine::space {
// Isothermal low-pressure atmosphere; no winds, rotation or ablation.
inline Vec destinationDrag(int b,double altitude,Vec v,double mass,double area,double dt){
 auto survey=surveySurface(b,0,0);double speed=norm(v);
 if(survey.pressure<=0||survey.temperature<=0||mass<=0||area<=0||speed<=0||dt<=0)return {};
 double rt=190.*survey.temperature,scale=rt/survey.gravity;
 double rho=survey.pressure/rt*std::exp(-std::max(0.,altitude)/scale);
 return v*(-std::min(1./dt,.5*rho*area*speed/mass));
}
// Body-relative circular parking orbit, independent of the home Flight state.
struct DestinationOrbit {
 int body=-1; Vec p{},v{}; double epoch=0; bool valid=false;
 bool establish(int b,Vec direction,double time){
  if(!validBody(b)||!std::isfinite(time))return false;
  double angle=std::atan2(direction.z,direction.x); if(!std::isfinite(angle))return false;
  body=b;epoch=time;valid=true; double r=celestial[b].radius+200000.,mu=6.67430e-11*celestial[b].mass;
  p={r*std::cos(angle),0,r*std::sin(angle)};double speed=std::sqrt(mu/r);v={-speed*std::sin(angle),0,speed*std::cos(angle)};return true;
 }
 void step(double dt){if(!valid||!std::isfinite(dt)||dt<=0)return;double r=norm(p),a=std::remainder(dt*norm(v)/r,2*pi),c=std::cos(a),s=std::sin(a);auto rotate=[&](Vec q){return Vec{q.x*c-q.z*s,q.y,q.x*s+q.z*c};};p=rotate(p);v=rotate(v);epoch+=dt;}
 double energy()const{return valid?dot(v,v)/2-6.67430e-11*celestial[body].mass/norm(p):0;}
};
}
