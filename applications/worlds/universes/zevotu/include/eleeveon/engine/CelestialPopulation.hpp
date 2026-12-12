#pragma once
#include "CelestialScale.hpp"
#include <cstdint>
#include <algorithm>
namespace eleeveon::engine::space {
struct MinorBody {double axis,ecc,radius,inclination,phase; int parent;};
inline double randomUnit(uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return double(n)/4294967296.;}
inline MinorBody asteroid(unsigned i){return {(i%2?2.1+1.1*randomUnit(i*7+1):30+20*randomUnit(i*7+1))*AU,.02+.18*randomUnit(i*7+2),10+50000*std::pow(randomUnit(i*7+3),5),.25*randomUnit(i*7+4),6.28318530718*randomUnit(i*7+5),-1};}
inline MinorBody comet(unsigned i){return {(8+70*randomUnit(i*11+1))*AU,.75+.23*randomUnit(i*11+2),500+15000*randomUnit(i*11+3),1.4*randomUnit(i*11+4),6.28318530718*randomUnit(i*11+5),-1};}
inline MinorBody dwarf(unsigned i){return {(35+8*i)*AU,.08+.2*randomUnit(i+99),350000+800000*randomUnit(i+77),.3*randomUnit(i+51),6.28318530718*randomUnit(i+32),-1};}
inline MinorBody moon(unsigned i){int p=i<24?4:i<44?5:6;unsigned j=i<24?i:i<44?i-24:i-44;return {celestial[p].radius*(4+3*j),.01+.04*randomUnit(i+81),10000+1800000*std::pow(randomUnit(i+15),3),.15*randomUnit(i+6),6.28318530718*randomUnit(i+8),p};}
struct OrbitPoint{double x,y,z;};
inline OrbitPoint minorPosition(MinorBody b,double seconds){double mu=b.parent<0?stellarMu:6.67430e-11*celestial[b.parent].mass;double m=std::remainder(b.phase+seconds*std::sqrt(mu/(b.axis*b.axis*b.axis)),6.28318530718);double e=m;for(int j=0;j<16;++j)e-=(e-b.ecc*std::sin(e)-m)/(1-b.ecc*std::cos(e));double y=b.axis*std::sqrt(1-b.ecc*b.ecc)*std::sin(e);return {b.axis*(std::cos(e)-b.ecc),y*std::cos(b.inclination),y*std::sin(b.inclination)};}
inline constexpr unsigned asteroidCount=100000,cometCount=32,dwarfCount=6,moonCount=60;
}
