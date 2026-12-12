#pragma once
#include <cmath>
#include "CelestialScale.hpp"
#include <algorithm>
namespace eleeveon::engine::planet {
constexpr double pi=3.14159265358979323846;
struct Vec {double x=0,y=0,z=0; Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};} Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};} Vec operator*(double s)const{return {x*s,y*s,z*s};}};
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline double norm(Vec a){return std::sqrt(dot(a,a));}
struct Geo {double lat=0,lon=0,alt=0;};
struct AtmosphericDefaults {double pressure=101325,temperature=288.15;};
inline AtmosphericDefaults configuredAtmosphere{};
struct Planet {double radius=space::celestial[2].radius, surfaceGravity=space::zevotuGravity, pressure=configuredAtmosphere.pressure, temperature=configuredAtmosphere.temperature, scaleHeight=287.05*temperature/surfaceGravity, rotationPeriod=86400, axialTilt=23.4*pi/180; double mu()const{return surfaceGravity*radius*radius;} double mass()const{return mu()/6.67430e-11;} };
inline Vec position(Planet p,Geo g){double r=p.radius+g.alt,c=std::cos(g.lat);return {r*c*std::cos(g.lon),r*std::sin(g.lat),r*c*std::sin(g.lon)};}
inline Geo geographic(Planet p,Vec v){return {std::atan2(v.y,std::hypot(v.x,v.z)),std::atan2(v.z,v.x),norm(v)-p.radius};}
inline Vec gravity(Planet p,Vec v){double r=norm(v);return r>0?v*(-p.mu()/(r*r*r)):Vec{};}
// Y-axis rotation; inertial velocity of air co-rotating with the surface.
inline Vec rotatingAirVelocity(Planet p,Vec v){double w=2*pi/p.rotationPeriod;return {-w*v.z,0,w*v.x};}
inline Vec rotateToInertial(Planet p,Vec v,double seconds){double a=std::remainder(seconds,p.rotationPeriod)*2*pi/p.rotationPeriod;return {v.x*std::cos(a)+v.z*std::sin(a),v.y,-v.x*std::sin(a)+v.z*std::cos(a)};}
inline double airTemperature(Planet p,double h){return std::max(216.65,p.temperature-.0065*std::clamp(h,0.,11000.));}
inline double pressure(Planet p,double h){h=std::max(0.,h);if(h<=11000)return p.pressure*std::pow(airTemperature(p,h)/p.temperature,p.surfaceGravity/(287.05*.0065));return pressure(p,11000)*std::exp(-(h-11000)*p.surfaceGravity/(287.05*airTemperature(p,11000)));}
inline double circularSpeed(Planet p,double h){return std::sqrt(p.mu()/(p.radius+h));}
inline double escapeSpeed(Planet p,double h){return std::sqrt(2.)*circularSpeed(p,h);}
inline double density(Planet p,double h){return pressure(p,h)/(287.05*airTemperature(p,h));}
inline double horizon(Planet p,double h){h=std::max(0.,h);return std::sqrt(h*(2*p.radius+h));}
// Azimuthal equidistant chart: radial ground distances are exact. East = x, south = z.
inline Geo atlasToGeo(Planet p,double x,double z,double h=0){double e=x-2000,s=z-2000,d=std::hypot(e,s),a=d/p.radius;if(d==0)return {0,0,h};return {std::asin(-s/d*std::sin(a)),std::atan2(e/d*std::sin(a),std::cos(a)),h};}
inline Vec geoToAtlas(Planet p,Geo g){double y=std::sin(g.lat),z=std::cos(g.lat)*std::sin(g.lon),x=std::cos(g.lat)*std::cos(g.lon),n=std::hypot(y,z);double a=std::atan2(n,x);if(n<1e-14)return {x<0?2000+p.radius*pi:2000,g.alt,2000};return {2000+p.radius*a*z/n,g.alt,2000-p.radius*a*y/n};}
struct Frame {Vec origin,east,up,south; Vec local(Vec v)const{v=v-origin;return {dot(v,east),dot(v,up),dot(v,south)};} Vec global(Vec v)const{return origin+east*v.x+up*v.y+south*v.z;}};
inline Frame frame(Planet p,Geo g){double a=g.lat,b=g.lon;return {position(p,g),{-std::sin(b),0,std::cos(b)},{std::cos(a)*std::cos(b),std::sin(a),std::cos(a)*std::sin(b)},{std::sin(a)*std::cos(b),-std::cos(a),std::sin(a)*std::sin(b)}};}
}
