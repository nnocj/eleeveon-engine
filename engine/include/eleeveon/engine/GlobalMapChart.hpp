#pragma once
#include "GlobalPlanetSpec.hpp"
namespace eleeveon::engine::planet::chart {
struct Point {double x=0,y=0;bool valid=false;};
// Azimuthal equidistant chart. Radial distance is exact, not an approximate
// latitude/longitude rectangle; the antipode is the singular outer boundary.
struct Chart {
 static constexpr double minSpan=25.;
 Geo center{};double radius=global::radiusMetres;double span=pi*global::radiusMetres*.999999; // metres from centre to chart edge
 double rotation=0; // radians, clockwise display rotation
 void rotate(double a){if(std::isfinite(a))rotation=std::remainder(rotation+a,2*pi);}
 double maximum()const{return pi*radius*.999999;}
 void zoom(double wheel){span=std::clamp(span*std::pow(1.35,-wheel),minSpan,maximum());}
 Point project(Geo g)const{auto f=frame(Planet{},center);auto d=global::unit(g);double e=dot(d,f.east),s=dot(d,f.south),u=dot(d,f.up),l=std::hypot(e,s),a=std::atan2(l,u);if(l<1e-12)return {0,0,u>0};double scale=radius*a/l/span;return {(e*std::cos(rotation)-s*std::sin(rotation))*scale,(e*std::sin(rotation)+s*std::cos(rotation))*scale,true};}
 bool inverse(double x,double y,Geo& out)const{double e=x*std::cos(rotation)+y*std::sin(rotation),s=-x*std::sin(rotation)+y*std::cos(rotation);x=e;y=s;double d=std::hypot(x,y)*span;if(!std::isfinite(d)||d>=pi*radius)return false;auto f=frame(Planet{},center);if(d<1e-8){out=center;return true;}double h=std::hypot(x,y),a=d/radius;auto v=f.up*std::cos(a)+(f.east*(x/h)+f.south*(y/h))*std::sin(a);out={std::atan2(v.y,std::hypot(v.x,v.z)),std::atan2(v.z,v.x),0};return true;}
 bool pan(double x,double y){Geo g;if(!inverse(x,y,g))return false;center=g;return true;}
};
inline Point headingVector(const Chart& c,Geo g,double heading){
 if(!std::isfinite(heading))return {};auto f=frame(Planet{},g);double delta=1e-5;
 auto v=f.up*std::cos(delta)+(f.east*std::sin(heading)-f.south*std::cos(heading))*std::sin(delta);
 Geo next{std::atan2(v.y,std::hypot(v.x,v.z)),std::atan2(v.z,v.x),g.alt};auto a=c.project(g),b=c.project(next);double n=std::hypot(b.x-a.x,b.y-a.y);if(!a.valid||!b.valid||n<1e-12)return {};return {(b.x-a.x)/n,(b.y-a.y)/n,true};
}
inline double bearing(Geo a,Geo b){auto f=frame(Planet{},a);auto v=global::unit(b);double e=dot(v,f.east),n=-dot(v,f.south);return std::fmod(std::atan2(e,n)*180/pi+360.,360.);}
}
