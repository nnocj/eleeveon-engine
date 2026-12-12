#include "eleeveon/engine/GlobalMapChart.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
int main(){using namespace eleeveon::engine;chart::Chart c;int cases=0;for(int lat=-90;lat<=90;lat+=15)for(int lon=-180;lon<180;lon+=30){c.center={lat*pi/180,lon*pi/180,0};for(int j=-90;j<=90;j+=15)for(int i=-180;i<180;i+=30){Geo g{j*pi/180,i*pi/180,0};auto a=c.project(g);if(!a.valid)continue;assert(std::abs(std::hypot(a.x,a.y)*c.span-global::distance(c.center,g))<1e-5);Geo b;if(!c.inverse(a.x,a.y,b))continue;assert(global::distance(g,b)<1e-5);++cases;}}
 for(int i=0;i<100;++i)c.zoom(1);assert(c.span==25.&&c.span==chart::Chart::minSpan);for(int i=0;i<100;++i)c.zoom(-1);assert(c.span==c.maximum());c.center={0,179*pi/180,0};c.span=1000000;assert(c.pan(.5,0));assert(c.center.lon<0);assert(std::abs(chart::bearing({0,0,0},{0,pi/2,0})-90)<1e-9);assert(std::abs(chart::bearing({0,0,0},{pi/2,0,0}))<1e-9);std::cout<<cases<<" spherical chart projection round trips\n";}
