#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct SuitSpec { const char* name; double oxygenSeconds, batterySeconds, thrust; bool vacuum; };
inline constexpr SuitSpec suits[]={{"Flight suit",0,3600,0,false},{"Launch/reentry suit",1800,3600,0,true},{"EVA suit",21600,28800,0.35,true},{"Planetary suit",14400,21600,0,true},{"Cryogenic suit",14400,14400,0,true},{"Heavy exploration suit",21600,21600,0,true}};
struct Astronaut {
 int selected=2; bool outside=false; double oxygen=21600,battery=28800,propellant=60,x=0,y=0,vx=0,vy=0,z=0,vz=0; bool emergency=false;
 bool equip(int i){if(outside||i<0||i>=6)return false;selected=i;oxygen=suits[i].oxygenSeconds;battery=suits[i].batterySeconds;propellant=60;emergency=false;return true;}
 bool exit(bool safe){if(!safe||outside||!suits[selected].vacuum||oxygen<=0||battery<=0)return false;outside=true;x=2;y=z=0;vx=vy=vz=0;return true;}
 bool board(){if(!outside||std::hypot(x,y,z)>3||std::hypot(vx,vy,vz)>.5)return false;outside=false;return true;}
 void step(double dt,double ax,double ay,double az=0){if(!outside||!std::isfinite(dt)||dt<=0||!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(az))return;dt=std::min(dt,.1);oxygen=std::max(0.,oxygen-dt);battery=std::max(0.,battery-dt);double n=std::hypot(ax,ay,az);if(n>0&&propellant>0&&battery>0&&oxygen>0&&suits[selected].thrust>0){double a=suits[selected].thrust/std::max(1.,n);double burn=std::min(dt,propellant);vx+=ax*a*burn;vy+=ay*a*burn;vz+=az*a*burn;propellant-=burn;}x+=vx*dt;y+=vy*dt;z+=vz*dt;emergency=oxygen<=0||battery<=0;}
};
}
