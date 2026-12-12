#pragma once
#include "raylib.h"
#include "RecoveryWorldAppearance.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
inline float ascentClamp(double x){return float(std::clamp(x,0.,1.));}
inline Color ascentSky(double altitude,int day=1,int minute=720){auto c=zevotuSkyColour(altitude,day,minute);return {(unsigned char)c.r,(unsigned char)c.g,(unsigned char)c.b,255};}
// The spherical render covers the distant horizon. This local patch adds atlas detail only where needed.
inline void ascentLandscape(double altitude,planet::Vec location,int minute=720){
 if(altitude>=20000)return;
 const double step=recoveryGridStep(altitude),ox=std::floor(location.x/step)*step,oz=std::floor(location.z/step)*step;
 if(altitude>1500&&(location.x<-14*step||location.z<-14*step||location.x>region::sideMetres()+14*step||location.z>region::sideMetres()+14*step))return;
 constexpr int n=24;Vector3 vertices[n+1][n+1];
 for(int i=0;i<=n;++i)for(int j=0;j<=n;++j){double x=ox+(i-n/2)*step,z=oz+(j-n/2)*step;float h=recoveryGround(x,z);double dx=x-location.x,dz=z-location.z;vertices[i][j]={float(dx),float(h-altitude-(dx*dx+dz*dz)/(2*planet::Planet{}.radius)),float(dz)};}
 double light=zevotuSurfaceLight(zevotuSun(720),minute);float fade=1.f-ascentClamp((altitude-12000.)/8000.);
 for(int i=0;i<n;++i)for(int j=0;j<n;++j){double x=ox+(i+.5-n/2)*step,z=oz+(j+.5-n/2)*step;double edge=std::hypot((x-location.x)/step,(z-location.z)/step);if(edge>12)continue;auto rgb=zevotuSurfaceColour(x,z);float alpha=fade*ascentClamp((12-edge)/2);Color c{(unsigned char)(rgb.r*light),(unsigned char)(rgb.g*light),(unsigned char)(rgb.b*light),(unsigned char)(255*alpha)};auto a=vertices[i][j],b=vertices[i+1][j],d=vertices[i][j+1],e=vertices[i+1][j+1];DrawTriangle3D(a,d,b,c);DrawTriangle3D(b,d,e,c);}
}
// Sparse bounded atmospheric layers, anchored to the same atlas coordinates as the ground.
inline void recoveryClouds(double altitude,planet::Vec location,int day,int minute){
 auto climate=labadi::climateAt(day,minute);if(altitude<1200||altitude>22000||climate.weather==labadi::Weather::Clear)return;
 const double grid=2200,ox=std::floor(location.x/grid)*grid,oz=std::floor(location.z/grid)*grid;int count=0;
 for(int i=-3;i<=3&&count<14;++i)for(int j=-3;j<=3&&count<14;++j){double x=ox+i*grid,z=oz+j*grid;double phase=std::sin(x*.00071+z*.00117+day*.27);if(phase<.25)continue;double height=2800+1100*phase;float fade=float(std::clamp(1.-std::abs(altitude-height)/18000.,0.,1.));if(fade<.08)continue;Color c=Fade(climate.daylight>.35f?RAYWHITE:GRAY,.18f*fade);for(int k=0;k<3;++k)DrawSphereEx({float(x-location.x+k*180),float(height-altitude),float(z-location.z+90*k)},230+50*k,5,7,c);++count;}
}
inline void ascentExhaust(double time,double throttle,double altitude,bool allowPadDust=true){
 float power=ascentClamp(throttle),air=1-ascentClamp(altitude/60000.);if(power<=0)return;
 float pulse=.96f+.04f*std::sin(float(time*17));float length=(7+5*(1-air))*power*pulse;
 for(int i=0;i<4;++i){float angle=i*1.5707963f,x=std::cos(angle)*.8f,z=std::sin(angle)*.8f;DrawCylinder({x,-2.1f-length,z},.32f,.65f+ .35f*(1-air),length,8,Fade(ORANGE,.65f));DrawCylinder({x,-2.1f-length*.4f,z},.27f,.35f,length*.4f,8,Fade(RAYWHITE,.85f));}
 if(air>.02f)for(int i=0;i<16;++i){float t=float(std::fmod(time*.8+i*.6180339,1.));float angle=i*2.399963f;float spread=t*(3+12*air);DrawSphereEx({std::cos(angle)*spread,-3-t*18,std::sin(angle)*spread},.5f+t*2,5,7,Fade(LIGHTGRAY,air*(1-t)*.25f));}
 if(allowPadDust&&altitude<35){float fade=1.f-ascentClamp(altitude/35.);for(int i=0;i<24;++i){float a=i*2.399963f,t=float(std::fmod(time*.65+i*.6180339,1.));float r=3+65*t;DrawSphereEx({std::cos(a)*r,-float(altitude)-1.5f+t*2,std::sin(a)*r},3+8*t,5,7,Fade(BEIGE,fade*(1-t)*.55f));}}
}
}
