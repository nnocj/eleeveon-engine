#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "raylib.h"
#include "Aerospace.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct FlightShell {
 enum Action {None,Quick,Map,Menu,Full,Sound,Return,Camera,HideMap,Close,Help,Exit,Service};
 struct Context {bool local=false,parked=false,exitReady=false,canReturn=false,serviceAvailable=false,marine=false;};
 struct Item {Action action;const char* label;};
 int popup=0; bool mini=true;
 Rectangle button(int i) const {float w=float(GetScreenWidth());return {w-216.f+72.f*(i%3),i<3?8.f:47.f,65.f,i<3?33.f:30.f};}
 Rectangle miniBounds(bool local=false) const {if(eleeveon::mobile::compactHud()){float size=std::clamp(GetScreenHeight()*.21f,76.f,132.f);return {GetScreenWidth()-size-12,eleeveon::mobile::active?48.f:64.f,size,size};}return local?Rectangle{float(std::max(12,GetScreenWidth()-200)),float(std::max(100,GetScreenHeight()-216)),180.f,160.f}:Rectangle{float(std::max(12,GetScreenWidth()-160)),float(std::max(100,GetScreenHeight()-190)),140.f,140.f};}
 Rectangle row(int i) const {return {float(GetScreenWidth()-252),88.f+i*34.f,240.f,30.f};}
 int items(Context c,Item* out)const{
  int n=0;auto add=[&](Action a,const char* l){out[n++]={a,l};};
  if(popup==1){
   if(c.parked)add(c.exitReady?Exit:None,c.exitReady?(c.marine?"Disembark rescue boat":"Exit spacecraft"):c.marine?"Awaiting marine pickup":"Awaiting exit clearance");
   else if(c.canReturn)add(Return,"Return to Zevotu");
   add(Map,c.local?"Zevotu surface map":"Orbital / universe map");add(Camera,"Next camera");add(Help,c.parked?"Recovery controls":"Spacecraft help");
   add(HideMap,mini?"Hide mini-map":"Show mini-map");
  }else{if(eleeveon::mobile::compactHud())add(Quick,"Quick access");add(Help,c.parked?"Ground recovery help":"Spaceflight controls");add(Sound,"Audio settings");if(!eleeveon::mobile::active)add(Full,"Toggle fullscreen");if(c.parked)add(c.exitReady?Exit:None,c.exitReady?(c.marine?"Disembark rescue boat":"Exit spacecraft"):c.marine?"Awaiting marine pickup":"Awaiting exit clearance");else if(c.canReturn)add(Return,"Return to Zevotu");}
  if(c.parked&&c.serviceAvailable)add(Service,"Terminal services");
  add(Close,"Close");return n;
 }
 Action input(Context c,bool showMini){
  if(eleeveon::mobile::compactHud()&&IsKeyPressed(KEY_ESCAPE)&&!popup){popup=3;return Menu;}
  if(IsKeyPressed(KEY_Q)){popup=popup==1?0:1;return Quick;}
  if(popup&&IsKeyPressed(KEY_ESCAPE)){popup=0;return Close;}
  if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return None;auto m=GetMousePosition();
  for(int i:{0,1,2,4,5})if((!eleeveon::mobile::compactHud()||i==1||i==2)&&CheckCollisionPointRec(m,button(i))){if(i==0||i==2){popup=popup==i+1?0:i+1;return i==0?Quick:Menu;}popup=0;return i==1?Map:i==4?Full:Sound;}
  if(popup){Item list[8];int n=items(c,list);for(int i=0;i<n;++i)if(CheckCollisionPointRec(m,row(i))){if(list[i].action==None)return Quick;if(list[i].action==Quick){popup=1;return Quick;}popup=0;return list[i].action;}popup=0;return Close;}
  if(mini&&showMini&&CheckCollisionPointRec(m,miniBounds(c.local)))return Map;return None;
 }
 void draw(const Flight& f,bool sound,bool showMini,Context c) const {
  auto paint=[](Rectangle r,const char* s,bool enabled=true){bool over=enabled&&CheckCollisionPointRec(GetMousePosition(),r);DrawRectangleRounded(r,.2f,4,over?Color{47,76,89,235}:Color{26,44,48,210});DrawText(s,int(r.x)+8,int(r.y)+8,14,enabled?RAYWHITE:GRAY);};
  if(!eleeveon::mobile::compactHud())paint(button(0),"QUICK");paint(button(1),"MAP");paint(button(2),"MENU");if(!eleeveon::mobile::compactHud()){paint(button(4),"FULL");paint(button(5),sound?"SOUND":"MUTE");}
  if(popup){Item list[8];int n=items(c,list);for(int i=0;i<n;++i)paint(row(i),list[i].label,list[i].action!=None);}
  if(c.local||!mini||!showMini)return;auto r=miniBounds();DrawRectangleRounded(r,.08f,4,{15,26,30,212});DrawText("ORBIT OVERVIEW",int(r.x)+8,int(r.y)+8,11,RAYWHITE);Vector2 centre{r.x+r.width*.5f,r.y+r.height*.57f};double radius=std::max(1.,f.planet.radius),scale=r.width*.32/std::max(radius,planet::norm(f.p));DrawCircleV(centre,float(radius*scale),{45,99,136,255});DrawCircleLines(int(centre.x),int(centre.y),float(radius*scale),SKYBLUE);auto point=[&](planet::Vec p,Color col){double x=p.x*scale,z=p.z*scale;double n=std::hypot(x,z);if(n>r.width*.38){x*=r.width*.38/n;z*=r.width*.38/n;}DrawCircleV({centre.x+float(x),centre.y+float(z)},3,col);};point(f.p,RED);if(f.station.active)point(f.station.p,GREEN);if(f.satellite.active)point(f.satellite.p,YELLOW);if(!eleeveon::mobile::compactHud())DrawText("XZ projection",int(r.x)+8,int(r.y)+125,10,LIGHTGRAY);
 }
};
}
