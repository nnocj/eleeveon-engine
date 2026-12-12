#include "eleeveon/engine/WeatherHazards.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
int main(){using namespace skyfield;
 double year=global::yearSeconds();assert(std::abs(year/86400-433)<1);assert(space::celestial[space::homeBody].orbit==1.12*space::AU);
 assert(std::abs(season(year/4)-pi/2)<1e-10);assert(std::abs(season(year))<1e-10);
 assert(sun({0,0,0},0).y<-.999);assert(sun({0,0,0},43200).y>.999);assert(sun({pi/2,0,0},year/4).y>.39);assert(sun({-pi/2,0,0},year/4).y<-.39);
 assert(diskOverlap(.005,.004,0)>.63&&diskOverlap(.005,.004,0)<.65);assert(diskOverlap(.005,.004,.02)==0);assert(diskOverlap(.005,.006,0)==1);assert(diskOverlap(.005,.005,.005)>.3);
 int n=0;double minIll=1,maxIll=0,maxAurora=0,maxEclipse=0;
 for(int day=0;day<434;day+=2)for(int lat=-90;lat<=90;lat+=30)for(int lon=-180;lon<=180;lon+=60){Geo g{lat*pi/180,lon*pi/180,0};double t=day*86400.+43200;auto a=at(g,t);auto w=weather::at(g,t);assert(std::abs(norm(a.sun)-1)<1e-10&&std::abs(norm(a.moon)-1)<1e-10);assert(std::abs(a.sun.y-std::sin(w.solarAngle))<1e-10);assert(a.illumination>=0&&a.illumination<=1&&a.obscuration>=0&&a.obscuration<=1&&a.aurora>=0&&a.aurora<=1);assert(a.sunRadius>.003&&a.sunRadius<.005&&a.moonRadius>.004&&a.moonRadius<.005);if(std::abs(lat)<55||a.sun.y>0)assert(a.aurora==0);minIll=std::min(minIll,a.illumination);maxIll=std::max(maxIll,a.illumination);maxAurora=std::max(maxAurora,a.aurora);assert(std::abs(norm(star(n%128,g,t))-1)<1e-10);++n;}
 // Locate a catalogue conjunction, then find the subsolar location. Refine
 // around conjunction using the orbital rates, not forced eclipse timestamps.
 double relative=space::orbitalAngularRate(space::moonBody)-space::orbitalAngularRate(space::homeBody);double t=std::fmod(solarLongitude0()-space::initialLongitude[space::moonBody]+2*pi,2*pi)/relative;
 auto eq=equatorial(season(t));double lon=pi-std::remainder(t,Planet{}.rotationPeriod)*2*pi/Planet{}.rotationPeriod;Geo g{std::asin(eq.y),lon,0};auto a=at(g,t);maxEclipse=a.obscuration;assert(maxEclipse>.9);assert(a.illumination<1e-8);assert(minIll<.001&&maxIll>.999&&maxAurora>.4);
 auto u=at({.4,pi,100},1000000),v=at({.4,-pi,100},1000000);assert(norm(u.sun-v.sun)<1e-10&&norm(u.moon-v.moon)<1e-10);
 std::cout<<n<<" sky position checks; moon illumination "<<minIll<<" to "<<maxIll<<"; conjunction obscuration "<<maxEclipse<<"; polar aurora maximum "<<maxAurora<<"\n";
}
