#pragma once
#include "DestinationOrbit.hpp"
namespace eleeveon::engine::space {
// Fictional isothermal survey atmosphere. Giant radii refer to the 1-bar level,
// not a surface. No ablation, wind, cloud microphysics or rotation.
struct ProbeAtmosphere { double pressure,temperature,gasConstant; };
inline ProbeAtmosphere probeAtmosphere(int b){
 switch(b){case 1:return {9200000,737,190};case 4:return {100000,165,3600};case 5:return {100000,135,3600};case 6:return {100000,76,3000};case 10:return {100000,70,3000};case 12:return {100000,60,3000};case 14:return {100000,52,3000};default:return {};}
}
inline bool probeSupported(int b){return probeAtmosphere(b).pressure>0;}
struct AtmosphericProbe {
 enum Phase { Stowed, Entry, SurveyLimit, Touchdown, Lost } phase=Stowed;
 int body=-1;Vec p{},v{};double elapsed=0,peakPressure=0,peakDynamicPressure=0;bool parachute=false;
 bool active()const{return phase==Entry;}
 double altitude()const{return probeSupported(body)?norm(p)-celestial[body].radius:0;}
 double pressure()const{if(!probeSupported(body))return 0;auto a=probeAtmosphere(body);return a.pressure*std::exp(std::clamp(-altitude()*celestial[body].gravity()/(a.gasConstant*a.temperature),-80.,8.));}
 double temperature()const{return probeAtmosphere(body).temperature;}
 // Dedicated 120 kg survey payload with its own idealized one-shot deorbit motor.
 // The carrier stays in parking orbit; its fuel is not used. The motor is not
 // modeled as a separately selectable launch vehicle.
 bool deploy(const DestinationOrbit& orbit,double payload){
  if(phase!=Stowed||!orbit.valid||!probeSupported(orbit.body)||payload<120||!std::isfinite(payload))return false;
  double r=norm(orbit.p),speed=norm(orbit.v),rad=celestial[orbit.body].radius,mu=6.67430e-11*celestial[orbit.body].mass;
  if(!std::isfinite(r+speed)||r<=rad||speed<=0)return false;
  double peri=rad-std::min(50000.,rad*.01),target=std::sqrt(mu*(2/r-2/(r+peri)));
  if(!std::isfinite(target)||speed-target<0||speed-target>500)return false;
  body=orbit.body;p=orbit.p;v=orbit.v*(target/speed);phase=Entry;peakPressure=pressure();return true;
 }
 void step(double dt){if(!active()||!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.1);double r=norm(p),speed=norm(v);auto a=probeAtmosphere(body);double rho=pressure()/(a.gasConstant*a.temperature);double q=.5*rho*speed*speed;peakPressure=std::max(peakPressure,pressure());peakDynamicPressure=std::max(peakDynamicPressure,q);
  if(q>8e6||elapsed>200000){phase=Lost;return;}if(speed<180&&pressure()>1000)parachute=true;
  double k=.5*rho*(parachute?1.2:.22)/120.; // semi-implicit drag, stable in dense air
  v=(v-p*(6.67430e-11*celestial[body].mass*dt/(r*r*r)))*(1/(1+k*speed*dt));p=p+v*dt;elapsed+=dt;
  peakPressure=std::max(peakPressure,pressure());
  if(celestial[body].solid&&altitude()<=0){p=p*(celestial[body].radius/norm(p));phase=norm(v)<=20?Touchdown:Lost;}
  else if(!celestial[body].solid&&pressure()>=200000){phase=SurveyLimit;}
 }
};
}
