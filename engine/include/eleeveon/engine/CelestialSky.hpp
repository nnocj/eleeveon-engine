#pragma once
#include "GlobalPlanetSpec.hpp"
namespace eleeveon::engine::planet::skyfield {
// Survey sky uses the established mean-solar 24h calendar. The ecliptic
// equinox is calibrated to the catalogue's Hunu direction at epoch zero.
// Existing orbital/recovery inertial frames are deliberately not migrated here.
inline double season(double epoch){return std::remainder(space::orbitalLongitude(space::homeBody,epoch)-space::configuredLongitude[space::homeBody],2*pi);}
inline double solarLongitude0(){return space::configuredLongitude[space::homeBody]+pi;}
inline Vec equatorial(double lon,double lat=0){double t=Planet{}.axialTilt;return {std::cos(lat)*std::cos(lon),std::sin(lat)*std::cos(t)+std::cos(lat)*std::sin(lon)*std::sin(t),std::cos(lat)*std::sin(lon)*std::cos(t)-std::sin(lat)*std::sin(t)};}
inline double rightAscension(Vec v){return std::atan2(v.z,v.x);}
inline double meridian(Geo g,double epoch){return rightAscension(equatorial(season(epoch)))+std::remainder(epoch,Planet{}.rotationPeriod)*2*pi/Planet{}.rotationPeriod+g.lon-pi;}
inline Vec local(Vec equ,Geo g,double epoch){double h=meridian(g,epoch);double along=equ.x*std::cos(h)+equ.z*std::sin(h);return {-equ.x*std::sin(h)+equ.z*std::cos(h),along*std::cos(g.lat)+equ.y*std::sin(g.lat),along*std::sin(g.lat)-equ.y*std::cos(g.lat)};}
inline Vec unit(Vec v){double n=norm(v);return n>0?v*(1/n):Vec{};}
inline Vec sun(Geo g,double epoch){return local(equatorial(season(epoch)),g,epoch);}
inline Vec moonCentre(Geo g,double epoch){return local(equatorial(space::orbitalLongitude(space::moonBody,epoch)-solarLongitude0()),g,epoch)*space::celestial[space::moonBody].orbit;}
inline double angle(Vec a,Vec b){return std::acos(std::clamp(dot(unit(a),unit(b)),-1.,1.));}
inline double diskOverlap(double a,double b,double d){if(d>=a+b)return 0;if(d<=std::abs(a-b))return std::min(a*a,b*b)/(a*a);double x=std::clamp((d*d+a*a-b*b)/(2*d*a),-1.,1.),y=std::clamp((d*d+b*b-a*a)/(2*d*b),-1.,1.);double area=a*a*std::acos(x)+b*b*std::acos(y)-.5*std::sqrt(std::max(0.,(-d+a+b)*(d+a-b)*(d-a+b)*(d+a+b)));return std::clamp(area/(pi*a*a),0.,1.);}
struct Sky {Vec sun,moon;double sunRadius,moonRadius,illumination,obscuration,aurora;};
inline Sky at(Geo g,double epoch){auto s=sun(g,epoch);auto m=moonCentre(g,epoch);auto ray=m-Vec{0,Planet{}.radius+g.alt,0};double sr=std::asin(space::stellarRadius/global::orbitalDistance),mr=std::asin(space::celestial[space::moonBody].radius/norm(ray));auto md=unit(ray);double illuminated=(1-dot(unit(m),s))*.5;double eclipse=s.y>0&&md.y>0?diskOverlap(sr,mr,angle(s,md)):0.;double activity=.5+.5*std::sin(epoch/(86400.*3.7)+.8*std::sin(epoch/(86400.*13.)));double aurora=std::clamp((std::abs(g.lat)/ (pi/180)-55.)/20.,0.,1.)*std::clamp((-s.y-.08)/.25,0.,1.)*activity;return {s,md,sr,mr,std::clamp(illuminated,0.,1.),eclipse,aurora};}
// Deterministic fixed stellar directions, not a real star catalogue.
inline Vec star(unsigned i,Geo g,double epoch){constexpr double golden=2.399963229728653;double y=1-2*(i+.5)/128.;return local(equatorial(i*golden,std::asin(y)),g,epoch);}
}
