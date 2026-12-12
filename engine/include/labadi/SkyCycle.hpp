#pragma once
#include "labadi/Climate.hpp"
#include "raylib.h"
#include <algorithm>
#include <cmath>
namespace labadi {
// Applies atmosphere to the already-rendered top-down world. No textures necessary.
inline void drawSkyCycle(int day,int minute,int region=0){
 ClimateSnapshot c=climateAt(day,minute,region);
 int w=GetScreenWidth(),h=GetScreenHeight();
 if(c.daylight<0.98f){
  float darkness=std::clamp(1.0f-c.daylight,0.0f,1.0f);
  unsigned char alpha=(unsigned char)(darkness*132.0f);
  DrawRectangle(0,0,w,h,{8,17,43,alpha});
 }
 if(c.phase==DayPhase::Dawn){DrawRectangle(0,0,w,h,{218,117,90,29});}
 if(c.phase==DayPhase::Evening||c.phase==DayPhase::Dusk){DrawRectangle(0,0,w,h,{245,121,68,36});}
 if(c.weather==Weather::Cloudy){DrawRectangle(0,0,w,h,{55,73,90,36});}
 if(c.weather==Weather::Haze){DrawRectangle(0,0,w,h,{196,169,115,39});}
 if(c.weather==Weather::Rain||c.weather==Weather::Storm){
  DrawRectangle(0,0,w,h,{40,57,72,(unsigned char)(c.weather==Weather::Storm?86:48)});
  // Deterministic screen-space rain streaks. Keeps CPU/GPU cost low.
  int drops=c.weather==Weather::Storm?125:68;
  float t=(float)GetTime();
  for(int i=0;i<drops;++i){
    float x=std::fmod(i*179.7f+t*71.f, float(w+40))-20.f;
    float y=std::fmod(i*131.3f+t*380.f, float(h+80))-40.f;
    DrawLineEx({x,y},{x-4.f,y+15.f},1.1f,{191,218,237,110});
  }
 }
}
}
