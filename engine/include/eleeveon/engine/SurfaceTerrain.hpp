#pragma once
#include <cmath>
#include <algorithm>
namespace eleeveon::engine::space {
inline double localRelief(int body,double x,double z){
 double h=1.8*std::sin(x*.045)*std::sin(z*.037)+.35*std::sin(x*.19+z*.11);
 if(body==2)return h;
 for(int i=0;i<7;++i){double a=i*2.399963+body*.7,r=24+i*13,cx=r*std::cos(a),cz=r*std::sin(a),radius=7+i%3*4;double d=std::hypot(x-cx,z-cz)/radius;h+=2.1*std::exp(-std::pow((d-1)*4,2))-3.4*std::exp(-d*d*3);}
 return h;
}
inline double terrainShade(double dx,double dz){return std::clamp((.8-.35*dx-.25*dz)/std::sqrt(1+dx*dx+dz*dz),.25,1.);}
}
