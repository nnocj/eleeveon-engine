#pragma once
#include "SurfaceExploration.hpp"
#include "RecoveryVisual.hpp"
#include "raylib.h"
#include "rlgl.h"
namespace eleeveon::engine::space {
inline void lunarLanderVisual(float legs){
 recoveryCapsuleVisual();
 DrawCylinder({0,-.65f,0},.65f,.95f,.43f,12,DARKGRAY);
 for(int i=0;i<4;++i){float a=i*1.5707963f,x=std::cos(a),z=std::sin(a);Vector3 foot{x*(1.4f+1.1f*legs),-.3f-.9f*legs,z*(1.4f+1.1f*legs)};DrawCylinderEx({x*1.25f,.35f,z*1.25f},foot,.09f,.07f,6,LIGHTGRAY);DrawCylinder(foot,.24f,.24f,.08f,8,GRAY);}
}
inline Color surfaceTint(int body,double shade){Color c=body==3?Color{174,102,65,255}:body==2?Color{108,133,83,255}:Color{145,139,132,255};return {static_cast<unsigned char>(c.r*shade),static_cast<unsigned char>(c.g*shade),static_cast<unsigned char>(c.b*shade),255};}
inline void drawSurfaceLandscape(const SurfaceExploration& s){
 constexpr int n=25; constexpr int step=4; int bx=int(std::floor(s.x/step))*step,bz=int(std::floor(s.z/step))*step;Vector3 v[n][n];
 for(int i=0;i<n;++i)for(int j=0;j<n;++j){float x=float(bx+(i-12)*step),z=float(bz+(j-12)*step);v[i][j]={x,float(s.height(x,z)),z};}
 for(int i=0;i<n-1;++i)for(int j=0;j<n-1;++j){auto p=v[i][j],q=v[i+1][j],r=v[i+1][j+1],t=v[i][j+1];auto c=surfaceTint(s.body,terrainShade((q.y-p.y)/step,(t.y-p.y)/step));DrawTriangle3D(p,t,q,c);DrawTriangle3D(q,t,r,c);}
 for(int i=0;i<32;++i){double a=i*2.399963,r=8+i*3.1,x=r*std::cos(a),z=r*std::sin(a);if(std::hypot(x-s.x,z-s.z)>40)continue;float size=.3f+.15f*(i%5);DrawSphereEx({float(x),float(s.height(x,z)),float(z)},size,4,6,surfaceTint(s.body,.55));}
 rlPushMatrix();rlTranslatef(0,float(s.height(0,0)+1.2),0);lunarLanderVisual(1);rlPopMatrix();
 float x=float(s.x),y=float(s.y),z=float(s.z);DrawCube({x,y+1.05f,z},.48f,.65f,.3f,WHITE);DrawCube({x,y+1.05f,z-.23f},.4f,.55f,.2f,GRAY);DrawSphereEx({x,y+1.55f,z},.24f,8,10,RAYWHITE);DrawSphereEx({x,y+1.55f,z+.15f},.17f,6,8,DARKBLUE);for(float side:{-1.f,1.f}){DrawCube({x+side*.34f,y+1.03f,z},.16f,.6f,.18f,WHITE);DrawCube({x+side*.13f,y+.38f,z},.19f,.7f,.22f,LIGHTGRAY);}
}
}
