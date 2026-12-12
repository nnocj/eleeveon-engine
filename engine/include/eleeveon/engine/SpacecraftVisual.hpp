#pragma once
#include "raylib.h"
#include "rlgl.h"
#include <cmath>
#include <algorithm>
#include <initializer_list>
namespace eleeveon::engine::space {
// Local visual units are metres at the surface; shared geometry for pad and flight.
inline void spacecraftVisual(int vehicle,int stage,int detail=16){
 const Color hull{220,225,229,255}, metal{105,116,126,255}, tile{42,48,55,255};
 float r=vehicle==8?1.65f:vehicle==4?2.7f:1.65f, length=vehicle==8?(stage==0?33.f:14.f):stage==0?23.f:9.f;
 if(vehicle==1||vehicle==7)r=1.8f;
 DrawCylinder({0,0,0},r,r,length,detail,hull);
 for(float y=1;y<length;y+=5)DrawCylinder({0,y,0},r+.025f,r+.025f,.14f,detail,metal);
 DrawCylinder({0,length,0},.15f,r,4.2f,detail,hull);
 DrawCylinder({0,-1.5f,0},r*.65f,r*.9f,1.5f,detail,tile);
 for(int i=0;i<4;++i){float a=i*1.5707963f;float x=std::cos(a)*r*.48f,z=std::sin(a)*r*.48f;DrawCylinder({x,-2.1f,z},.32f,.55f,.75f,detail,metal);}
 if(stage==0&&(vehicle==1||vehicle==4||vehicle==7)){for(float s:{-1.f,1.f}){float x=s*(r+1.05f);DrawCylinder({x,0,0},.95f,.95f,19,detail,hull);DrawCylinder({x,19,0},0,.95f,3,detail,hull);DrawCylinder({x,-.8f,0},.5f,.8f,.8f,detail,tile);}}
 // Winged first-stage carrier has broad delta wings for the runway takeoff.
 if(vehicle==7&&stage==0){for(float side:{-1.f,1.f}){Vector3 root{side*1.8f,22.f,-.4f},tip{side*20.f,3.f,-.4f},tail{side*1.8f,1.f,-.4f};DrawTriangle3D(root,tip,tail,hull);DrawTriangle3D(root,tail,tip,tile);}}
 if(vehicle==8){for(float side:{-1.f,1.f}){for(float y:{2.f,length-1.f}){Vector3 a{side*r,y,0},b{side*(r+1.25f),y-2,0},c{side*r,y-3,0};DrawTriangle3D(a,b,c,metal);DrawTriangle3D(a,c,b,tile);}DrawCube({0,5,side*(r+.12f)},.8f,.35f,.5f,metal);}}
 if(vehicle==1||vehicle==7){float y=stage==0?12.f:3.f;DrawCube({0,y,1.8f},2.3f,7.5f,2.2f,hull);DrawSphereEx({0,y+3.6f,1.8f},1.12f,8,12,hull);DrawCube({0,y+2.8f,2.85f},1.5f,.65f,.12f,{37,68,91,255});for(float s:{-1.f,1.f}){Vector3 a{0,y-3,2},b{s*5,y-3,2},c{0,y+1,2};DrawTriangle3D(a,b,c,tile);DrawTriangle3D(a,c,b,hull);}}
 else {for(int i=0;i<4;++i){float a=i*1.5707963f;DrawSphereEx({std::cos(a)*r*.88f,length+.5f,std::sin(a)*r*.88f},.26f,6,8,{40,70,90,255});}}
}
inline void runwayCarrierGearVisual(){
 for(float x:{-2.f,2.f}){DrawCylinderEx({x,3,-1.5f},{x,3,-2.5f},.12f,.12f,6,GRAY);DrawCylinderEx({x-.25f,3,-2.5f},{x+.25f,3,-2.5f},.4f,.4f,8,DARKGRAY);}
 DrawCylinderEx({0,18,-1.5f},{0,18,-2.5f},.12f,.12f,6,GRAY);DrawCylinderEx({-.25f,18,-2.5f},{.25f,18,-2.5f},.4f,.4f,8,DARKGRAY);
}
inline void launchComplexVisual(bool rocket,int vehicle=0){
 const Color concrete{133,140,145,255},steel{86,99,111,255};
 DrawCube({0,-.35f,0},30,.7f,30,concrete);DrawCube({0,.35f,0},10,.7f,10,steel);
 DrawCube({0,.72f,0},5,.08f,5,{34,37,41,255});
 for(float x:{-9.f,-5.f})for(float z:{-2.f,2.f})DrawCube({x,16,z},.45f,32,.45f,steel);
 for(int y=0;y<32;y+=4){DrawCube({-7,float(y),0},4.5f,.25f,4.5f,steel);for(float z:{-2.f,2.f}){DrawLine3D({-9,float(y),z},{-5,float(y+4),z},LIGHTGRAY);DrawLine3D({-5,float(y),z},{-9,float(y+4),z},LIGHTGRAY);}}
 DrawCube({-3,22,0},5,.35f,1.2f,steel);DrawCube({-7,32,0},5,.5f,5,steel);DrawSphereEx({-7,32.5f,0},.35f,6,8,RED);
 for(float x:{-13.f,13.f})for(float z:{-13.f,13.f}){DrawCube({x,2,z},.2f,4,.2f,steel);DrawSphereEx({x,4,z},.25f,6,8,YELLOW);}
 for(int i=-12;i<=12;i+=3)DrawCube({float(i),.015f,14},1.4f,.03f,.25f,YELLOW);
 if(rocket){rlPushMatrix();rlTranslatef(0,2.9f,0);spacecraftVisual(vehicle,0);rlPopMatrix();}
}
}
