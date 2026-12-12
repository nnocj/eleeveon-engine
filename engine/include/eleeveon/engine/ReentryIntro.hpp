#pragma once
#include "raylib.h"
#include "RaylibGradientCompat.hpp"
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
// A bounded, procedural cinematic; no textures, video decoder or simulation state.
inline void drawReentryIntro(float t){
 const float w=float(GetScreenWidth()),h=float(GetScreenHeight()),s=std::min(w,h)/640.f;
 ClearBackground({5,10,23,255});
 for(int i=0;i<100;++i){float x=std::fmod(i*137.37f+t*8,w),y=std::fmod(i*71.13f+t*13,h);DrawCircle(int(x),int(y),s*.8f,Fade(RAYWHITE,.35f));}
 const Vector2 planet{w*.55f,h*2.1f};float radius=h*1.48f;
 for(int i=12;i>=1;--i)DrawCircleV(planet,radius+i*3*s,Fade(SKYBLUE,.025f*i));
 DrawCircleV(planet,radius,{18,65,95,255});
 float x=w*(.28f+.37f*std::min(t/4.f,1.f)),y=h*(.28f+.15f*std::min(t/4.f,1.f));
 // Plasma streams behind the heat shield; deterministic particles, no allocations.
 for(int i=0;i<100;++i){float a=std::fmod(i*.071f+t*.85f,1.f),j=std::sin(i*17.13f+t*8)*(.3f+a);float px=x-a*300*s,py=y-a*115*s+j*45*s;float r=(3+12*(1-a))*s;::eleeveon::engine::raylib_compat::circleGradient(Vector2{px,py},r,Fade(i%3?ORANGE:YELLOW,(1-a)*.8f),Fade(RED,0));}
 ::eleeveon::engine::raylib_compat::circleGradient(Vector2{x,y},75*s,Fade(ORANGE,.55f),Fade(RED,0));
 DrawTriangle({x-38*s,y-35*s},{x-38*s,y+35*s},{x+35*s,y}, {174,187,201,255});
 DrawEllipse(int(x+24*s),int(y),16*s,39*s,{52,45,48,255});
 DrawEllipseLines(int(x+24*s),int(y),16*s,39*s,ORANGE);
 DrawCircle(int(x-16*s),int(y-9*s),9*s,{35,76,102,255});
 float a=std::clamp((t-3.f)/1.2f,0.f,1.f);int fs=int(std::min(w*.12f,84*s));const char* title="ZEVOTU";
 DrawText("ELEEVEON WORLDS",int(w/2-MeasureText("ELEEVEON WORLDS",20*s)/2),int(h*.69f),int(20*s),Fade(RAYWHITE,a));
 DrawText(title,int(w/2-MeasureText(title,fs)/2),int(h*.74f),fs,Fade(RAYWHITE,a));
 DrawText("ENTER / ESC TO SKIP",16,int(h-28),14,Fade(RAYWHITE,.65f));
}
inline void playReentryIntro(){double start=GetTime();while(!WindowShouldClose()){float t=float(GetTime()-start);if(t>=5.5f||IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_SPACE)||IsMouseButtonPressed(MOUSE_BUTTON_LEFT))break;BeginDrawing();drawReentryIntro(t);EndDrawing();}}
}
