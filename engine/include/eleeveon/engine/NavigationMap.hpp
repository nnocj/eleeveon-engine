#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct NavigationMap {
 bool headingUp=true, automatic=true;
 float heading=0, rotation=0, coverage=1, manual=1;
 bool ready=false;
 static float wrap(float a){return std::remainder(a,360.f);}
 void zoom(float steps){manual=std::clamp(manual*std::pow(1.2f,-steps),.08f,3.f);}
 void step(float bearing,float speed,float dt){
  float blend=1-std::exp(-8.f*std::clamp(dt,0.f,.1f));
  if(!ready){heading=bearing;rotation=headingUp?-bearing:0;ready=true;}
  heading=wrap(heading+wrap(bearing-heading)*blend);
  rotation=wrap(rotation+wrap((headingUp?-heading:0)-rotation)*blend);
  float target=manual*(automatic?1+std::clamp(std::abs(speed)/25.f,0.f,1.5f):1.f);
  coverage+=(target-coverage)*blend;
 }
 float arrow()const{return wrap(heading+rotation);}
};
}
