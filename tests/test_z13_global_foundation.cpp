#ifdef NDEBUG
#undef NDEBUG
#endif
#include "GlobalPlanetSpec.hpp"
#include "UniversalNavigationModel.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
int main(){using namespace global;using namespace planet;
 auto p=plannedPlanet(); Planet active;assert(active.radius==p.radius&&std::abs(active.surfaceGravity-p.surfaceGravity)<1e-12);assert(std::abs(active.scaleHeight-p.scaleHeight)<1e-8);assert(p.radius==6100000&&p.surfaceGravity>9.39&&p.surfaceGravity<9.41);assert(std::abs(p.mass()/massKg-1)<1e-12);assert(std::abs(areaKm2-467594650.56)<1);assert(yearSeconds()/86400>432&&yearSeconds()/86400<434);assert(relativeInsolation()>.79&&relativeInsolation()<.80);assert(orbits.size()==15&&orbits[4].id==homeId);for(size_t i=0;i<orbits.size();++i){assert(orbits[i].id!=moonId);for(size_t j=i+1;j<orbits.size();++j)assert(orbits[i].id!=orbits[j].id);}for(size_t i=1;i<orbits.size();++i)assert(orbits[i].au>orbits[i-1].au);assert(std::abs(openOceanFraction+iceFreeLandFraction+iceFraction-1)<1e-12);
 Geo a{0,179*pi/180,0},b{0,-179*pi/180,0};assert(std::abs(distance(a,b)-radiusMetres*2*pi/180)<1e-6);auto middle=interpolate(a,b,.5);assert(std::abs(std::abs(middle.lon)-pi)<1e-10);assert(std::abs(distance(a,middle)-distance(a,b)*.5)<1e-6);Geo c{0,0,0},d{0,pi,0};assert(std::abs(distance(c,interpolate(c,d,.5))-radiusMetres*pi*.5)<1e-6);
 for(int i:space::planetOrder)for(int j:space::planetOrder)if(i!=j)assert(std::abs(std::remainder(space::initialLongitude[i]-space::initialLongitude[j],2*pi))>.1);
 for(int i:space::planetOrder){auto a=space::systemPlanetPosition(i,0),b=space::systemPlanetPosition(i,1);assert(norm(a-b)>1e-5);assert(std::abs(norm(a)-norm(b))<1e-10);}
 // Actual rendezvous geometry with independent phases, for outbound and return.
 for(int body:space::planetOrder){if(body==space::homeBody)continue;space::Flight f;f.orbit=true;f.stage=1;f.fuel=1e8;space::Transfer t;assert(t.begin(body,f));for(double epoch:{0.,12345678.,86400.*600}){auto plan=space::planTransfer(t,f,epoch);assert(plan.valid&&plan.wait>=0);double depart=epoch+plan.wait;double angle=space::orbitalLongitude(2,depart);assert(std::abs(std::remainder(space::orbitalLongitude(body,depart+t.duration)-angle-pi,2*pi))<1e-9);auto back=t;std::swap(back.startRadius,back.endRadius);back.origin=body;back.destination=2;auto r=space::planTransfer(back,f,epoch);assert(r.valid);double start=epoch+r.wait;assert(std::abs(std::remainder(space::orbitalLongitude(2,start+back.duration)-space::orbitalLongitude(body,start)-pi,2*pi))<1e-9);}}
 // Exact analytic endpoint: even when rounded subtraction/addition differs by an ulp,
 // a step that covers the full remaining duration must perform arrival once.
 for(double duration:{.17,1.23456789,433.27,216543.123,86400.*365.25}){
  for(double fraction:{.01,.13,.35,.67,.91}){space::Transfer t;t.active=true;t.duration=duration;t.elapsed=duration*fraction;const double remaining=t.duration-t.elapsed;t.step(remaining);assert(t.arrived&&!t.active&&t.elapsed==t.duration&&t.progress()==1.);t.step(1.);assert(t.elapsed==t.duration);}}
 std::cout<<"Global foundation: planned dimensions, spherical GPS and 84 transfer window checks passed\n";
}
