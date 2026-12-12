#pragma once
#include "raylib.h"
#include <algorithm>
namespace eleeveon::engine::space {
struct FlightAction { int key; const char* label; };
inline Rectangle flightActionRect(int i,int count){float w=std::min(150.f,(GetScreenWidth()-24.f)/std::min(count,4));return {12+(i%4)*w,float(GetScreenHeight()-78-( (count-1)/4-i/4)*34),w-4,30};}
inline int flightActionClick(const FlightAction* actions,int count){if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return 0;for(int i=0;i<count;++i)if(CheckCollisionPointRec(GetMousePosition(),flightActionRect(i,count)))return actions[i].key;return 0;}
inline void drawFlightActions(const FlightAction* actions,int count){for(int i=0;i<count;++i){auto r=flightActionRect(i,count);bool hover=CheckCollisionPointRec(GetMousePosition(),r);DrawRectangleRec(r,hover?Color{49,83,119,245}:Color{17,30,48,235});DrawRectangleLinesEx(r,1,Color{94,133,170,255});int fs=std::max(9,std::min(15,int(r.width*1.65f/(1+TextLength(actions[i].label)))));DrawText(actions[i].label,int(r.x+5),int(r.y+(r.height-fs)/2),fs,RAYWHITE);}}
}
