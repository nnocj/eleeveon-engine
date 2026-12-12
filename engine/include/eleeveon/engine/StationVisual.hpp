#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "raylib.h"
#include "rlgl.h"
#include "StationInterior.hpp"
namespace eleeveon::engine::space {
inline void stationExterior(){
 DrawCylinder({0,-2,0},1.2f,1.2f,4,16,LIGHTGRAY);
 for(int i=-2;i<=2;++i)DrawCylinder({0,float(i)*.8f,0},1.25f,1.25f,.09f,16,GRAY);
 DrawCube({0,0,0},12,.25f,.25f,GRAY);
 for(float side:{-1.f,1.f}){DrawCube({side*4,0,0},5,.08f,3,{25,48,100,255});for(int j=0;j<=10;++j){float x=side*(1.5f+j*.5f);DrawLine3D({x,.05f,-1.5f},{x,.05f,1.5f},SKYBLUE);}for(int j=0;j<3;++j)DrawLine3D({side*1.5f,.05f,-1.f+j},{side*6.5f,.05f,-1.f+j},GRAY);}
 DrawCube({0,0,2},1.7f,1.7f,4,LIGHTGRAY);DrawCylinder({0,2,0},.75f,.75f,.4f,16,DARKGRAY);DrawSphereEx({0,2.45f,0},.12f,6,8,LIME);
}
inline void drawStationInterior(const StationInterior& s){
 ClearBackground({8,12,20,255});Camera3D c{};c.position={s.x,1.55f,s.z};c.target={s.x+std::sin(s.yaw),1.55f,s.z+std::cos(s.yaw)};c.up={0,1,0};c.fovy=65;c.projection=CAMERA_PERSPECTIVE;BeginMode3D(c);
 DrawCube({0,-.12f,6},3.6f,.24f,14,GRAY);DrawCube({0,2.8f,6},3.6f,.2f,14,LIGHTGRAY);
 for(float side:{-1.f,1.f}){DrawCube({side*1.8f,1.4f,6},.18f,2.8f,14,{185,195,205,255});for(int i=1;i<13;i+=2){DrawCube({side*1.65f,1.4f,float(i)},.18f,2.65f,.12f,GRAY);DrawCube({side*1.58f,1.35f,float(i)+.5f},.12f,.65f,.7f,DARKGRAY);DrawCube({side*1.5f,1.5f,float(i)+.5f},.04f,.25f,.45f,SKYBLUE);}}
 for(int i=0;i<13;i+=2)DrawCube({0,2.66f,float(i)},.8f,.04f,.65f,RAYWHITE);
 DrawCube({0,1.4f,-.8f},3.5f,2.8f,.15f,GRAY);DrawCube({0,1.1f,-.69f},1.25f,2.1f,.08f,DARKGRAY);DrawCube({0,1.4f,13},3.5f,2.8f,.15f,GRAY);DrawCube({0,1.5f,12.89f},2,1,.06f,{20,45,85,255});EndMode3D();
 DrawText("ORBITAL STATION | Pressurized module",15,15,18,WHITE);DrawText(eleeveon::mobile::hint("WASD / arrows move | RMB look | E return at airlock","Use direction controls | Drag to look | Use at airlock"),15,GetScreenHeight()-28,14,WHITE);if(std::hypot(s.x,s.z)<=1.3f)DrawText("E: return to spacecraft",15,45,16,LIME);
}
}
