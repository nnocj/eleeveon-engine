#pragma once
#include "SurfaceSurvey.hpp"
#include "SurfaceTerrain.hpp"
#include "Astronaut.hpp"
namespace eleeveon::engine::space {
// Local equatorial survey sandbox, not a physical landing transition.
struct SurfaceExploration {
 int body=-1; double x=0,z=0,y=0,vy=0; bool active=false,grounded=true; double originLon=0;
 double height(double a,double b) const {
  if(!validBody(body))return 0;
  double r=celestial[body].radius;
  return surveySurface(body,b/r,originLon+a/r).elevation-surveySurface(body,0,originLon).elevation+localRelief(body,a,b)-localRelief(body,0,0);
 }
 bool begin(int b,Astronaut& suit,double lon=0){if(active||suit.outside||!suitSuitable(suit.selected,surveySurface(b,0,std::isfinite(lon)?lon:0))||suit.oxygen<=0||suit.battery<=0)return false;body=b;originLon=std::isfinite(lon)?lon:0;x=z=vy=0;y=height(0,0);grounded=active=true;return true;}
 bool leave(){if(!active||std::hypot(x,z)>3||!grounded)return false;active=false;return true;}
 void step(double dt,double dx,double dz,bool jump,Astronaut& suit){if(!active||!std::isfinite(dt)||dt<=0||!std::isfinite(dx)||!std::isfinite(dz))return;dt=std::min(dt,.05);suit.oxygen=std::max(0.,suit.oxygen-dt);suit.battery=std::max(0.,suit.battery-dt);suit.emergency=suit.oxygen<=0||suit.battery<=0;double g=celestial[body].gravity();if(!suit.emergency){double n=std::max(1.,std::hypot(dx,dz));x=std::clamp(x+dx/n*3*dt,-120.,120.);z=std::clamp(z+dz/n*3*dt,-120.,120.);if(jump&&grounded){vy=3;grounded=false;}}double floor=height(x,z);if(grounded)y=floor;else{vy-=g*dt;y+=vy*dt;if(y<=floor){y=floor;vy=0;grounded=true;}}}
};
}
