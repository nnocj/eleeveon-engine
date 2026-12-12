#pragma once
#include "CelestialScale.hpp"
#include "PlanetaryFrame.hpp"
#include <array>
#include <algorithm>
namespace eleeveon::engine::global {
// Active radius/mass and planned stellar-orbit migration.
inline constexpr double radiusMetres=space::zevotuRadius, referenceRadius=space::referenceRadius, referenceMass=space::referenceMass;
inline constexpr double massKg=space::zevotuMass;
inline constexpr double surfaceGravity=space::zevotuGravity;
inline constexpr double areaKm2=4*planet::pi*radiusMetres*radiusMetres/1e6;
inline constexpr double orbitalDistance=space::celestial[space::homeBody].orbit, daySeconds=86400.;
inline constexpr double openOceanFraction=.45, iceFreeLandFraction=.30, iceFraction=.25;
inline constexpr int homeId=2, moonId=7;
struct PlannedOrbit {int id; double au;};
inline constexpr auto orbits=[] {std::array<PlannedOrbit,space::planetCount> a{};for(int i=0;i<space::planetCount;++i){int id=space::planetOrder[i];a[i]={id,space::celestial[id].orbit/space::AU};}return a;}();
inline double yearSeconds(){return 2*planet::pi*std::sqrt(std::pow(orbitalDistance,3)/space::stellarMu);}
inline double relativeInsolation(){return std::pow(space::AU/orbitalDistance,2);}
inline planet::Planet plannedPlanet(){planet::Planet p; p.radius=radiusMetres;p.surfaceGravity=surfaceGravity;p.rotationPeriod=daySeconds;p.scaleHeight=287.05*p.temperature/p.surfaceGravity;return p;}
// Great-circle distance and interpolation across poles and antimeridian, without
// scaling the existing local atlas. Radius argument permits staged migration.
inline planet::Vec unit(planet::Geo g){return {std::cos(g.lat)*std::cos(g.lon),std::sin(g.lat),std::cos(g.lat)*std::sin(g.lon)};}
inline double centralAngle(planet::Geo a,planet::Geo b){auto u=unit(a),v=unit(b);planet::Vec c{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};return std::atan2(planet::norm(c),std::clamp(planet::dot(u,v),-1.,1.));}
inline double distance(planet::Geo a,planet::Geo b,double radius=radiusMetres){return radius*centralAngle(a,b);}
inline planet::Geo interpolate(planet::Geo a,planet::Geo b,double t){t=std::clamp(t,0.,1.);if(t==0)return a;if(t==1)return b;auto u=unit(a),v=unit(b);double angle=centralAngle(a,b);auto tangent=v-u*planet::dot(u,v);double n=planet::norm(tangent);if(n<1e-12){if(angle<1e-10)return {a.lat,a.lon,a.alt+(b.alt-a.alt)*t};planet::Vec axis=std::abs(u.y)<.9?planet::Vec{0,1,0}:planet::Vec{1,0,0};tangent=axis-u*planet::dot(axis,u);n=planet::norm(tangent);}auto w=u*std::cos(t*angle)+tangent*(std::sin(t*angle)/n);return {std::atan2(w.y,std::hypot(w.x,w.z)),std::atan2(w.z,w.x),a.alt+(b.alt-a.alt)*t};}
}
