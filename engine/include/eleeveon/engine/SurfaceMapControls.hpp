#pragma once
#include "eleeveon/engine/MapViewport.hpp"
#include "raylib.h"
namespace eleeveon::engine {
// The shared full-screen atlas controller. Minimap heading-up behaviour is independent.
struct SurfaceMapControls {
 enum class Drag {None,Pan,Rotate,Angle};
 Drag drag=Drag::None; bool rotateMode=false; MapTwist twist;
 struct Layout {Rectangle bar,mode,north,angle;};
 static Layout layout(Rectangle p){
  float w=std::min(370.f,p.width-20.f),x=p.x+10,y=p.y+34;
  return {{x,y,w,34},{x+4,y+4,88,26},{x+w-68,y+4,64,26},{x+100,y+4,w-176,26}};
 }
 static bool inside(Vector2 p,Rectangle r){return CheckCollisionPointRec(p,r);}
 void input(MapViewport& view,Rectangle panel,float dt,float width,float height,bool allowPin){
  auto l=layout(panel); auto m=GetMousePosition();
  bool left=IsMouseButtonDown(MOUSE_BUTTON_LEFT),right=IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
  bool leftPress=IsMouseButtonPressed(MOUSE_BUTTON_LEFT),rightPress=IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
  float scale=view.scale(panel.width,panel.height,width,height);
  float elapsed=std::clamp(dt,0.f,.1f);
  view.pan((float(IsKeyDown(KEY_LEFT))-float(IsKeyDown(KEY_RIGHT)))*320*elapsed,(float(IsKeyDown(KEY_UP))-float(IsKeyDown(KEY_DOWN)))*320*elapsed,scale,width,height);
  if(IsKeyPressed(KEY_LEFT_BRACKET))view.setRotation(std::round(view.rotation)-1.f);
  if(IsKeyPressed(KEY_RIGHT_BRACKET))view.setRotation(std::round(view.rotation)+1.f);
  if(GetTouchPointCount()==2){
   auto a=GetTouchPosition(0),b=GetTouchPosition(1);
   if((twist.tracking||(inside(a,panel)&&inside(b,panel)&&!inside(a,l.bar)&&!inside(b,l.bar)))){
    drag=Drag::None;view.rotate(twist.step(GetTouchPointId(0),GetTouchPointId(1),{a.x,a.y},{b.x,b.y}));
#if defined(__ANDROID__)
    view.scrollAt(std::log(twist.zoomRatio)/std::log(1.2f),(a.x+b.x)*.5f-panel.x-panel.width*.5f,(a.y+b.y)*.5f-panel.y-panel.height*.5f,panel.width,panel.height,width,height);
#endif
    return;
   }
  }
  twist.clear();
  if(!left&&!right)drag=Drag::None;
  if(leftPress&&inside(m,l.bar)){
   drag=Drag::None;
   if(inside(m,l.mode))rotateMode=!rotateMode;
   else if(inside(m,l.north))view.setRotation(0);
   else if(inside(m,l.angle))drag=Drag::Angle;
  }else if((leftPress||rightPress)&&inside(m,panel)&&!inside(m,l.bar)){
   drag=(rightPress||rotateMode)?Drag::Rotate:Drag::Pan;
  }
  if(drag==Drag::Angle&&left){float t=std::clamp((m.x-l.angle.x-8.f)/std::max(1.f,l.angle.width-16.f),0.f,1.f);view.setRotation(std::round(t*359.f));}
  else if((left||right)&&!leftPress&&!rightPress){auto d=GetMouseDelta();if(drag==Drag::Rotate)view.rotate(d.x*.55f);else if(drag==Drag::Pan)view.pan(d.x,d.y,scale,width,height);}
  if(!inside(m,panel)||inside(m,l.bar))return;
  if(allowPin&&IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)){
   auto p=view.screenOffsetToWorld(m.x-panel.x-panel.width*.5f,m.y-panel.y-panel.height*.5f,scale);view.mark(p.x,p.y,width,height);
  }
  float wheel=GetMouseWheelMove();
  if(rotateMode||IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))view.rotate(wheel*10.f);else view.scrollAt(wheel,m.x-panel.x-panel.width*.5f,m.y-panel.y-panel.height*.5f,panel.width,panel.height,width,height);
 }
 void draw(const MapViewport& view,Rectangle panel)const{
  auto l=layout(panel);if(l.angle.width<24)return;
  DrawRectangleRounded(l.bar,.16f,4,{19,37,45,240});
  auto button=[](Rectangle r,const char* label,bool on){DrawRectangleRounded(r,.15f,4,on?Color{43,101,127,255}:Color{44,66,76,255});DrawText(label,int(r.x+7),int(r.y+7),12,RAYWHITE);};
  button(l.mode,rotateMode?"ROTATE ON":"ROTATE",rotateMode);button(l.north,"NORTH",false);
  float ax=l.angle.x+8,aw=l.angle.width-16,y=l.angle.y+19;
  DrawLineEx({ax,y},{ax+aw,y},3,{99,132,145,255});
  for(int i=0;i<=4;i++){float x=ax+aw*i/4;DrawLineEx({x,y-3},{x,y+3},1,LIGHTGRAY);}
  DrawCircleV({ax+aw*std::min(view.rotation,359.f)/359.f,y},5,SKYBLUE);
  DrawText(TextFormat("Angle %03d deg",int(std::floor(view.rotation+.5f))%360),int(ax),int(l.angle.y+1),12,RAYWHITE);
 }
};
}
