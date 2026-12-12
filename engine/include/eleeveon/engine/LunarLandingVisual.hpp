#pragma once
#include "DestinationDescent.hpp"
#include "SurfaceLandscapeVisual.hpp"
namespace eleeveon::engine::space {
inline void drawLunarLanding(const DestinationDescent& d,double time,bool craft){
 SurfaceExploration site;site.body=d.body;
 float legs=float(std::clamp((150.-d.altitude)/100.,0.,1.));
 float ground=-float(d.altitude)-1.2f-float(site.height(0,0));
 float step=float(std::clamp(d.altitude*.12,4.,120.));
 constexpr int n=25;Vector3 v[n][n];
 for(int i=0;i<n;++i)for(int j=0;j<n;++j){float x=(i-12)*step,z=(j-12)*step;v[i][j]={x,ground+float(site.height(x,z)),z};}
 DrawPlane({0,ground-.8f,0},{step*90,step*90},surfaceTint(d.body,.65));
 for(int i=0;i<n-1;++i)for(int j=0;j<n-1;++j){auto p=v[i][j],q=v[i+1][j],r=v[i+1][j+1],t=v[i][j+1];auto c=surfaceTint(d.body,terrainShade((q.y-p.y)/step,(t.y-p.y)/step));DrawTriangle3D(p,t,q,c);DrawTriangle3D(q,t,r,c);}
 float throttle=float(d.appliedThrottle);
 if(craft){rlPushMatrix();rlRotatef(float(d.tilt*180/3.141592653589793),0,0,1);lunarLanderVisual(legs);if(throttle>.001f){float len=std::max(.12f,std::min(.35f+6.f*std::sqrt(throttle),float(d.altitude)+.4f));Vector3 nozzle{0,-.65f,0};DrawCylinderEx(nozzle,{0,-.65f-len,0},.25f,.85f,len>0?12:6,Fade(ORANGE,.65f));DrawCylinderEx(nozzle,{0,-.65f-len*.65f,0},.18f,.38f,12,YELLOW);}rlPopMatrix();}
 if(throttle>.001f&&d.altitude<25){float strength=throttle*float(1-d.altitude/25);for(int i=0;i<20;++i){float a=i*2.399963f,t=float(std::fmod(time*.7+i*.137,1.)),r=1+t*12;float x=r*std::cos(a),z=r*std::sin(a);DrawSphereEx({x,ground+float(site.height(x,z))+.15f+t*.3f,z},.15f+t*.45f,4,6,Fade(BEIGE,strength*(1-t)*.65f));}}
}
}
