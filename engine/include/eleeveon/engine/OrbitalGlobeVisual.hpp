#pragma once
#include "raylib.h"
#include "rlgl.h"
#include "PlanetaryFrame.hpp"
#include "GlobeMotion.hpp"
#include "PlanetMaterial.hpp"
#include "RecoveryWorldAppearance.hpp"
#include "AscentCamera.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
inline float orbitalBlend(double altitude){float t=float(std::clamp((altitude-10000.)/90000.,0.,1.));return t*t*(3-2*t);}
// Camera-relative sphere, with bounded visual scale independent of flight physics.
inline void orbitalGlobeVisual(int w,int h,double altitude,double radius,double longitude,double latitude,double seconds,double period,float yaw,float pitch,float zoom){
 if(radius<=0||w<=0||h<=0)return;
 float blend=orbitalBlend(altitude);if(blend<=0)return;
 float r=10.f;float distance=float(r*ascentGlobeDistance(altitude,radius,zoom));
 // Follow the spacecraft radial direction; drag offsets remain independent.
 yaw+=float(1.5707963267948966-longitude); pitch=std::clamp(pitch+float(latitude),-1.55f,1.55f);
 Camera3D c{};c.target={0,0,0};c.position={distance*std::cos(pitch)*std::sin(yaw),distance*std::sin(pitch),distance*std::cos(pitch)*std::cos(yaw)};c.up={0,1,0};c.fovy=45;c.projection=CAMERA_PERSPECTIVE;
 BeginMode3D(c);
 auto point=[&](double a,double b){return Vector3{r*float(std::cos(a)*std::cos(b)),r*float(std::sin(a)),r*float(std::cos(a)*std::sin(b))};};
 for(int i=0;i<24;++i)for(int j=0;j<48;++j){double a=-1.57079632679+i*3.14159265359/24,b=j*6.28318530718/48,da=3.14159265359/24,db=6.28318530718/48;double lat=a+da*.5,lon=globeBodyLongitude(b+db*.5,seconds,period);auto q=planet::geoToAtlas({}, {lat,lon,0});auto rgb=zevotuSurfaceColour(q.x,q.z);double light=zevotuSurfaceLight(planet::position({},{lat,lon,0})*(1./planet::Planet{}.radius),720);Color base{(unsigned char)rgb.r,(unsigned char)rgb.g,(unsigned char)rgb.b,255};Color tint{(unsigned char)(base.r*light),(unsigned char)(base.g*light),(unsigned char)(base.b*light),(unsigned char)(255*blend)};auto A=point(a,b),B=point(a+da,b),C=point(a+da,b+db),D=point(a,b+db);DrawTriangle3D(A,B,C,tint);DrawTriangle3D(A,C,D,tint);}
 EndMode3D();
}
// Far geometry uses the same camera rays as the metre-scale foreground.
// The separate depth range avoids losing precision across planetary distances.
inline void physicalGlobeVisual(const Camera3D& local,planet::Planet p,planet::Vec craft,double seconds,int minute=720){
 double altitude=planet::norm(craft)-p.radius;if(altitude<1500||p.radius<=0)return;
 const double scale=100./p.radius;auto f=planet::frame(p,planet::geographic(p,craft));
 auto scaled=[&](Vector3 v){return Vector3{float(v.x*scale),float(v.y*scale),float(v.z*scale)};};
 Camera3D c=local;c.position=scaled(local.position);
 auto direction=planet::Vec{local.target.x-local.position.x,local.target.y-local.position.y,local.target.z-local.position.z};
 double length=planet::norm(direction);if(length<1e-9)return;
 c.target={c.position.x+float(direction.x/length),c.position.y+float(direction.y/length),c.position.z+float(direction.z/length)};
 BeginMode3D(c);rlDisableDepthMask();
 auto point=[&](double a,double b){return Vector3{float(100*std::sin(a)*std::cos(b)),float(100*(std::cos(a)-1)-altitude*scale),float(100*std::sin(a)*std::sin(b))};};
 // Keep the near rings dense enough to resolve the tiny handcrafted region; bound work to the visible cap.
 auto ring=[](int i){return 3.141592653589793*std::pow(i/128.,2.4);};
 double cy=c.position.y+100+altitude*scale,cn=std::sqrt(c.position.x*c.position.x+cy*cy+c.position.z*c.position.z);double horizon=std::acos(std::clamp(100./std::max(100.,cn),0.,1.))+std::atan2(std::hypot(c.position.x,c.position.z),cy)+.025;
 rlBegin(RL_TRIANGLES);
 for(int i=0;i<128&&ring(i)<=horizon;++i)for(int j=0;j<96;++j){double a=ring(i),aa=ring(i+1),b=j*6.283185307179586/96,bb=(j+1)*6.283185307179586/96;
 double m=(a+aa)*.5,n=(b+bb)*.5;double nx=std::sin(m)*std::cos(n),ny=std::cos(m),nz=std::sin(m)*std::sin(n);
 if(nx*c.position.x+ny*cy+nz*c.position.z<99.5)continue;
 auto normal=f.east*nx+f.up*ny+f.south*nz;auto fixed=planet::rotateToInertial(p,normal,seconds);auto atlas=planet::geoToAtlas(p,planet::geographic(p,fixed));auto rgb=zevotuSurfaceColour(atlas.x,atlas.z);double light=zevotuSurfaceLight(fixed,minute);rlColor4ub((unsigned char)(rgb.r*light),(unsigned char)(rgb.g*light),(unsigned char)(rgb.b*light),255);
 auto vertex=[&](double u,double v){auto q=point(u,v);rlVertex3f(q.x,q.y,q.z);};vertex(a,b);vertex(aa,bb);vertex(aa,b);vertex(a,b);vertex(a,bb);vertex(aa,bb);
 }rlEnd();rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();
}

}
