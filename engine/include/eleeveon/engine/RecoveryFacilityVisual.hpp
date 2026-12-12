#pragma once
#include "RecoveryDestination.hpp"
#include "raylib.h"
namespace eleeveon::engine::space {
// Site coordinates are shared by navigation, terrain rendering and map labels.
// Relative to the booster deck: contact is 25 m above deck for tower capture.
inline void boosterRecoveryFacilityVisual(Vector3 site,bool tower,double arms,float attachment=25.f){
 DrawCube({site.x,site.y-1.1f,site.z},30,2.2f,30,DARKGRAY);
 DrawCircle3D({site.x,site.y+.03f,site.z},8,{1,0,0},90,YELLOW);
 if(tower){
  DrawCube({site.x+8,site.y+18,site.z},3,36,4,GRAY);
  for(int i=0;i<9;++i){float y=site.y+i*4.f;DrawLine3D({site.x+6.5f,y,site.z-2},{site.x+9.5f,y+4,site.z-2},LIGHTGRAY);DrawLine3D({site.x+9.5f,y,site.z+2},{site.x+6.5f,y+4,site.z+2},LIGHTGRAY);}
  float closure=float(std::clamp(arms,0.,1.));
  DrawCube({site.x+8,site.y+attachment,site.z},3.5f,1.5f,5.f,DARKGRAY);
  for(int side:{-1,1}){float tipZ=site.z+side*(5.f-3.1f*closure);DrawCylinderEx({site.x+8,site.y+attachment,site.z+side*3.f},{site.x-2,site.y+attachment,tipZ},.48f,.48f,8,LIGHTGRAY);DrawSphereEx({site.x-2,site.y+attachment,tipZ},.55f,6,8,ORANGE);}
  DrawSphereEx({site.x+8,site.y+36.4f,site.z},.35f,5,6,RED);
 }
}
inline void recoverySiteMarkings(RecoveryDestination dest,bool pad,bool dark){
 // Follow the natural terrain for every marker rather than installing a floating slab.
 constexpr int segments=32;const double radius=dest.radius;
 auto point=[&](double x,double z,double lift){return Vector3{float(x),float(recoveryGround(x,z)+lift),float(z)};};
 for(int i=0;i<segments;++i){double a=2*planet::pi*i/segments,b=2*planet::pi*(i+1)/segments;
  if(pad){auto centre=point(dest.x,dest.z,.045);auto v0=point(dest.x+radius*.93*std::cos(a),dest.z+radius*.93*std::sin(a),.045),v1=point(dest.x+radius*.93*std::cos(b),dest.z+radius*.93*std::sin(b),.045);DrawTriangle3D(centre,v1,v0,DARKGRAY);DrawTriangle3D(centre,v0,v1,DARKGRAY);}
  auto p=point(dest.x+radius*std::cos(a),dest.z+radius*std::sin(a),.07),q=point(dest.x+radius*std::cos(b),dest.z+radius*std::sin(b),.07);
  DrawLine3D(p,q,pad?YELLOW:RAYWHITE);
  if(i%4==0)DrawSphereEx({p.x,p.y+.17f,p.z},.24f,5,6,dark?GREEN:YELLOW);
 }
 for(int side:{-1,1}){
  double r=pad?5:10;
  DrawLine3D(point(dest.x-r,dest.z+side*r,.10),point(dest.x+r,dest.z+side*r,.10),YELLOW);
  DrawLine3D(point(dest.x+side*r,dest.z-r,.10),point(dest.x+side*r,dest.z+r,.10),YELLOW);
 }
 // Low perimeter service shelter, clear of the approach zone and ground contact.
 auto shelter=point(dest.x,dest.z+radius+13,2.1);
 DrawCube(shelter,10,4,8,LIGHTGRAY);DrawCube({shelter.x,shelter.y+.4f,shelter.z-4.05f},8,1.6f,.1f,SKYBLUE);
}
inline void oceanRecoveryMarkers(bool dark){
 const auto dest=capsuleOceanZone;
 for(int i=0;i<8;++i){double a=2*planet::pi*i/8,x=dest.x+dest.radius*.85*std::cos(a),z=dest.z+dest.radius*.85*std::sin(a);if(recoveryLand(x,z))continue;
  DrawCylinder({float(x),.05f,float(z)},.5f,.75f,1.3f,8,ORANGE);DrawSphereEx({float(x),1.5f,float(z)},.25f,5,6,dark?YELLOW:RAYWHITE);
 }
}
}
