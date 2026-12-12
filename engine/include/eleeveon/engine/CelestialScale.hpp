#pragma once
#include <cmath>
#include <array>
namespace eleeveon::engine::space {
inline constexpr const char* stellarName="Hunu";
inline constexpr double AU=149597870700., stellarMu=1.32712440018e20, stellarRadius=695700000.;
inline constexpr double zevotuRadius=6100000., referenceRadius=6371000., referenceMass=5.9722e24;
inline constexpr double zevotuMass=referenceMass*(zevotuRadius/referenceRadius)*(zevotuRadius/referenceRadius)*(zevotuRadius/referenceRadius);
inline constexpr double zevotuGravity=6.67430e-11*zevotuMass/(zevotuRadius*zevotuRadius);
struct CelestialScale {double radius,mass,orbit; bool solid; double gravity()const{return 6.67430e-11*mass/(radius*radius);} double period()const{return 6.283185307179586*std::sqrt(orbit*orbit*orbit/stellarMu);} };
// Fictional bodies with Solar-System-like physical dimensions, SI units.
inline constexpr int bodyCount=16, homeBody=2, moonBody=7, planetCount=15;
inline constexpr bool validBody(int id){return id>=0&&id<bodyCount;}
inline constexpr bool isPlanet(int id){return validBody(id)&&id!=moonBody;}
inline constexpr std::array<int,planetCount> planetOrder{{0,8,1,9,2,3,4,5,6,10,11,12,13,14,15}};
inline constexpr CelestialScale celestial[bodyCount]={{2439700,3.3011e23,.30*AU,true},{6051800,4.8675e24,.65*AU,true},{zevotuRadius,zevotuMass,1.12*AU,true},{3389500,6.4171e23,1.65*AU,true},{69911000,1.8982e27,5.2*AU,false},{58232000,5.6834e26,9.5*AU,false},{25362000,8.681e25,19.2*AU,false},{1737400,7.342e22,384400000,true},
{4200000,1.5e24,.45*AU,true},{5100000,3.2e24,.85*AU,true},
{21000000,5.0e25,29.5*AU,false},{7100000,7.5e24,43.*AU,true},{17500000,3.5e25,61.*AU,false},{6000000,4.8e24,87.*AU,true},{14500000,2.1e25,125.*AU,false},{5300000,3.1e24,180.*AU,true}};
// Stable IDs: home=2, moon=7; orbital order is not an array index.
// Independent initial longitudes (radians), shared by navigation and transfer planning.
inline constexpr double initialLongitude[bodyCount]={0.43,2.14,4.27,1.28,5.38,3.12,0.97,2.62,5.96,3.63,1.79,4.83,2.88,.18,5.12,3.96};
inline std::array<double,bodyCount> configuredLongitude=[] {std::array<double,bodyCount> a{};for(int i=0;i<bodyCount;++i)a[i]=initialLongitude[i];return a;}();
inline double orbitalAngularRate(int body){return std::sqrt((body==7?6.67430e-11*celestial[2].mass:stellarMu)/std::pow(celestial[body].orbit,3));}
inline double orbitalLongitude(int body,double seconds){return std::remainder(configuredLongitude[body]+orbitalAngularRate(body)*seconds,6.283185307179586);}
}
