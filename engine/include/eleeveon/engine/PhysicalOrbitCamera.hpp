#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
inline double physicalChaseDistance(double altitude,double radius,double zoom,double base){
 double t=std::clamp((altitude-1200.)/198800.,0.,1.); t=t*t*(3-2*t);
 double manual=std::clamp((zoom-1.05)/10.95,0.,1.);
 return base+std::max(0.,altitude)*.35*t+radius*3*manual*manual*manual*t;
}
inline double cinematicChaseDistance(double altitude,double radius,double zoom,double base,int mode){
 if(mode==5)return physicalChaseDistance(altitude,radius,zoom,base);
 double t=std::clamp((altitude-1200.)/198800.,0.,1.); t=t*t*(3-2*t);
 return base*(1.+.65*t)*std::clamp(zoom/1.05,1.,2.5);
}
inline double localRenderScale(double distance){return std::min(1.,100./std::max(1.,distance));}
}
