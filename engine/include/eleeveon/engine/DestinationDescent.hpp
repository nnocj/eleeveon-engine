#pragma once
#include "SurfaceSurvey.hpp"
#include "DestinationOrbit.hpp"
namespace eleeveon::engine::space {
struct DestinationDescent {
 int body=-1; double altitude=0,speed=0,fuel=0,appliedThrottle=0,horizontal=0,dry=0,exhaust=0,flow=0; bool active=false,landed=false,failed=false,orbital=false; Vec p{},v{}; double tilt=0, ascentReserve=0, returnReserve=0, dragArea=0;
 bool begin(int b,double available){if(active||landed||!validBody(b)||!celestial[b].solid||!std::isfinite(available)||available<0)return false;body=b;altitude=1000;speed=0;fuel=available;active=true;failed=false;return true;}
 bool begin(const DestinationOrbit& o,const Flight& f){if(!o.valid||!poweredSurfaceSupported(o.body)||active||landed||f.dry<=0||f.fuel<0||!std::isfinite(f.dry+f.fuel)||f.stage!=1)return false; auto s=f.stageSpec(f.stage);if(s.exhaust<=0||s.flow<=0)return false; *this={};body=o.body;p=o.p;v=o.v;fuel=f.fuel;dry=f.dry;exhaust=s.exhaust;flow=s.flow;dragArea=f.recoveryProfile().dragArea;altitude=norm(p)-celestial[body].radius;if(altitude<=0||!std::isfinite(altitude)||flow*exhaust/(dry+fuel)<=celestial[body].gravity())return false;horizontal=norm(v);active=orbital=true;return true;}
 bool reserveForDeparture(double ascentKg,double returnKg){if(!active||!orbital||ascentReserve>0||returnReserve>0||ascentKg<0||returnKg<0||!std::isfinite(ascentKg+returnKg)||ascentKg+returnKg>=fuel)return false;ascentReserve=ascentKg;returnReserve=returnKg;fuel-=ascentKg+returnKg;dry+=ascentKg+returnKg;return true;}
 const char* status()const{return horizontal>100?"ORBITAL BRAKING":appliedThrottle<.001&&altitude>400?"BALLISTIC COAST - ENGINES IDLE":altitude>1000?"POWERED BRAKING":"FINAL POWERED DESCENT";}
 void step(double dt,double throttle){if(!active||!std::isfinite(dt)||dt<=0||!std::isfinite(throttle))return;dt=std::min(dt,.05);double g=celestial[body].gravity();if(orbital){double r=norm(p),mu=6.67430e-11*celestial[body].mass;Vec up=p*(1/r);double vr=dot(v,up);Vec tangent=v-up*vr;horizontal=norm(tangent);double maxA=flow*exhaust/(dry+fuel);double localG=mu/(r*r),safeDecel=std::max(.1,(maxA-localG)*.55);
// Kill orbital velocity with a short retrograde burn, then coast ballistically.
// Reserve thrust for a braking-distance-controlled vertical landing, rather than
// spending propellant fighting gravity from the top of a 200 km parking orbit.
Vec acc{};
if(horizontal>2.0){acc=tangent*(-std::min(maxA,horizontal/dt)/horizontal);}
else {double low=std::sqrt(std::clamp(altitude,0.,400.)*.8)+.5;
 double desired=-std::sqrt(std::max(0.,altitude-400.)*2*safeDecel+low*low);
 double radial=localG-horizontal*horizontal/r+(desired-vr)*(altitude<400?1.5:1.2);
 acc=up*std::max(0.,radial)-tangent*1.5;
}
double mag=norm(acc);if(mag>maxA)acc=acc*(maxA/mag);double cost=norm(acc)*(dry+fuel)*dt/exhaust;if(cost>fuel){acc=acc*(fuel/cost);cost=fuel;}fuel-=cost;appliedThrottle=norm(acc)/maxA;if(norm(acc)>1e-6){double target=std::atan2(norm(acc-up*dot(acc,up)),dot(acc,up));tilt+=(target-tilt)*(1-std::exp(-3*dt));}v=v+(acc-up*(mu/(r*r))+destinationDrag(body,altitude,v,dry+fuel,dragArea,dt))*dt;p=p+v*dt;altitude=norm(p)-celestial[body].radius;up=p*(1/norm(p));speed=-dot(v,up);horizontal=norm(v+up*speed);if(altitude<=0){altitude=0;active=false;appliedThrottle=0;landed=std::abs(speed)<=3&&horizontal<=2;failed=!landed;if(landed){p=up*celestial[body].radius;v={};}}return;}double thrust=std::clamp(throttle,0.,1.)*g*3;double cost=thrust*dt*.5;if(cost>fuel){thrust=0;cost=0;}appliedThrottle=thrust/(3*g);fuel-=cost;speed+=(g-thrust)*dt;altitude-=speed*dt;if(altitude<=0){altitude=0;active=false;appliedThrottle=0;landed=std::abs(speed)<=3;failed=!landed;}}
 double automaticThrottle()const{double desired=std::min(45.,std::sqrt(std::max(0.,altitude))*1.5+.5);return std::clamp((celestial[body].gravity()+(speed-desired)*2)/(3*celestial[body].gravity()),0.,1.);}
 double clockRate()const{return orbital?1.+19.*std::clamp((altitude-500.)/19500.,0.,1.):1.;}
};
}
