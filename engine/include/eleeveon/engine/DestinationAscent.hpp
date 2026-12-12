#pragma once
#include "DestinationOrbit.hpp"
#include "SurfaceSurvey.hpp"
namespace eleeveon::engine::space {
// Finite thrust, planar body-relative ascent. No atmospheric ascent model.
struct DestinationAscent {
 enum Phase {Idle, Checks, Climb, Insertion, Complete, Failed};
 Phase phase=Idle; int body=-1; Vec p{},v{}; double fuel=0,dry=0,exhaust=0,flow=0,elapsed=0,throttle=0, tilt=0, initialFuel=0,dragArea=0; const char* status="";
 bool active()const{return phase==Checks||phase==Climb||phase==Insertion;}
 double altitude()const{return body<0?0:norm(p)-celestial[body].radius;}
 bool begin(int b,const Flight& f,const DestinationOrbit& orbit){if(active()||!poweredSurfaceSupported(b)||!orbit.valid||orbit.body!=b||!f.recoveryCapable()||f.stage!=1||f.dry<=0||!std::isfinite(f.dry+f.fuel)||norm(orbit.p)<1.)return false; *this={};body=b;fuel=f.fuel;initialFuel=fuel;dry=f.dry;exhaust=f.stageSpec(f.stage).exhaust;flow=f.stageSpec(f.stage).flow;dragArea=f.recoveryProfile().dragArea;double r=celestial[b].radius,mu=6.67430e-11*celestial[b].mass;double need=1.25*std::sqrt(mu/r);if(fuel<=0||exhaust*std::log1p(fuel/dry)<need||flow*exhaust/(dry+fuel)<celestial[b].gravity()*1.2){phase=Failed;status="Insufficient ascent propellant or thrust";return false;}p=orbit.p*( (r+2)/norm(orbit.p));phase=Checks;status="Hatch secured; departure checks";return true;}
 void step(double dt,DestinationOrbit& orbit){if(!active())return;dt=std::clamp(dt,0.,.05);elapsed+=dt;if(phase==Checks){if(elapsed>=5){phase=Climb;status="Destination liftoff confirmed";}return;}double r=norm(p),mu=6.67430e-11*celestial[body].mass,a=altitude();Vec up=p*(1/r),east{-up.z,0,up.x};double vr=dot(v,up),vt=dot(v,east),target=200000.,vc=std::sqrt(mu/r);double desired=std::clamp((target-a)*.015,0.,180.);double tv=vc*std::clamp((a-1000.)/90000.,0.,1.);double ar=mu/(r*r)-vt*vt/r+(desired-vr)*.12,at=(tv-vt)*.08;Vec acc=up*ar+east*at;double maxA=flow*exhaust/(dry+fuel),mag=norm(acc);if(mag>maxA)acc=acc*(maxA/mag);double cost=norm(acc)*(dry+fuel)*dt/exhaust;if(cost>fuel){phase=Failed;status="Ascent failed: propellant exhausted";throttle=0;return;}fuel-=cost;tilt=std::atan2(dot(acc,east),dot(acc,up));throttle=norm(acc)/maxA;v=v+(acc-up*(mu/(r*r))+destinationDrag(body,a,v,dry+fuel,dragArea,dt))*dt;p=p+v*dt;if(altitude()<0){phase=Failed;status="Ascent failed: surface impact";return;}if(a>90000){phase=Insertion;status="Orbital insertion in progress";}if(std::abs(a-target)<500&&std::abs(vr)<2&&std::abs(vt-vc)<2){orbit.body=body;orbit.p=p;orbit.v=v;orbit.valid=true;orbit.epoch+=elapsed;phase=Complete;throttle=0;status="Destination orbit achieved";} }
};
}
