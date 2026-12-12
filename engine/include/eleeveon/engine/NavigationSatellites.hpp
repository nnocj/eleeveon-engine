#pragma once
#include "PlanetaryFrame.hpp"
#include <array>
#include <limits>
namespace eleeveon::engine::navigation {
using namespace planet;
// Independent artificial navigation constellation. Six orbital planes, four
// spacecraft each; Lumera is not part of the constellation. SI units.
inline constexpr int satelliteCount=24;
inline constexpr double inclination=55*pi/180, orbitalAltitude=20200000.;
inline Vec satellitePosition(Planet p,int id,double seconds){
 if(id<0||id>=satelliteCount||!std::isfinite(seconds))return {};
 double r=p.radius+orbitalAltitude, omega=std::sqrt(p.mu()/(r*r*r));
 int plane=id/4, slot=id%4;
 double a=2*pi*plane/6.,u=std::remainder(omega*seconds+slot*pi/2+plane*pi/12,2*pi);
 Vec x{std::cos(a),0,std::sin(a)}, y{-std::sin(a)*std::cos(inclination),std::sin(inclination),std::cos(a)*std::cos(inclination)};
 return (x*std::cos(u)+y*std::sin(u))*r;
}
inline Vec fixedSatellite(Planet p,int id,double seconds){return rotateToInertial(p,satellitePosition(p,id,seconds),seconds);}
struct Observation {Vec position{};double range=0;};
struct Fix {bool valid=false;int visible=0;Geo geo{};double clockBias=0,residual=0;};
inline bool solve4(double a[4][5],double out[4]){
 for(int i=0;i<4;++i){int pivot=i;for(int j=i+1;j<4;++j)if(std::abs(a[j][i])>std::abs(a[pivot][i]))pivot=j;
  if(std::abs(a[pivot][i])<1e-10)return false;for(int k=i;k<5;++k)std::swap(a[i][k],a[pivot][k]);double d=a[i][i];for(int k=i;k<5;++k)a[i][k]/=d;
  for(int j=0;j<4;++j)if(j!=i){double f=a[j][i];for(int k=i;k<5;++k)a[j][k]-=f*a[i][k];}}
 for(int i=0;i<4;++i)out[i]=a[i][4];return true;
}
// Geometric pseudorange receiver, four unknowns (x,y,z and receiver clock
// bias). Ideal measurements: no ionospheric delay, terrain or antenna model.
inline Fix receiver(Planet p,Geo truth,double seconds,double bias=1500.,double maskDegrees=5.){
 Fix f;if(!std::isfinite(seconds)||!std::isfinite(truth.lat)||!std::isfinite(truth.lon)||!std::isfinite(truth.alt)||!std::isfinite(bias)||std::abs(truth.lat)>pi/2||truth.alt < -1000)return f;
 Vec actual=position(p,truth),up=actual*(1/norm(actual));std::array<Observation,satelliteCount> obs{};
 for(int i=0;i<satelliteCount;++i){auto s=fixedSatellite(p,i,seconds);auto d=s-actual;double range=norm(d);if(dot(d,up)/range>=std::sin(maskDegrees*pi/180)){obs[f.visible++]={s,range+bias};}}
 if(f.visible<4)return f;
 Vec estimate{};double clock=0;
 for(int iter=0;iter<20;++iter){double normal[4][5]{};for(int i=0;i<f.visible;++i){auto d=estimate-obs[i].position;double r=norm(d);if(r<1)return f;double j[4]={d.x/r,d.y/r,d.z/r,1.};double residual=obs[i].range-r-clock;for(int k=0;k<4;++k){for(int l=0;l<4;++l)normal[k][l]+=j[k]*j[l];normal[k][4]+=j[k]*residual;}}
  double step[4]{};if(!solve4(normal,step))return f;Vec delta{step[0],step[1],step[2]};estimate=estimate+delta;clock+=step[3];if(norm(delta)<1e-5&&std::abs(step[3])<1e-5)break;}
 double sum=0;for(int i=0;i<f.visible;++i){double e=norm(estimate-obs[i].position)+clock-obs[i].range;sum+=e*e;}
 f.residual=std::sqrt(sum/f.visible);if(!std::isfinite(f.residual)||f.residual>.01||norm(estimate)<p.radius*.9)return f;
 f.geo=geographic(p,estimate);f.clockBias=clock;f.valid=true;return f;
}
}
