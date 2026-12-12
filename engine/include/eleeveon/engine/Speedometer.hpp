#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "SpeedometerModel.hpp"
#include "raylib.h"
namespace eleeveon::engine {
// A screen-space instrument only: no changes to simulation time or vehicle state.
class Speedometer {
 SpeedometerLayout layout_{}, compactLayout_{.5f,0.f,true,true};
 bool lastCompact_=true;
 static constexpr const char* compactConfig="zevotu-speedometer-compact.cfg";
 SpeedometerLayout& selectedLayout(){return eleeveon::mobile::compactHud()?compactLayout_:layout_;}
 const SpeedometerLayout& selectedLayout()const{return eleeveon::mobile::compactHud()?compactLayout_:layout_;}
 const char* selectedConfig()const{return eleeveon::mobile::compactHud()?compactConfig:config;}
 bool dragging_=false, captured_=false;
 Vector2 offset_{};
 static constexpr const char* config="zevotu-speedometer.cfg";
 float width()const{if(eleeveon::mobile::compactHud())return std::max(1.f,std::min(144.f,float(GetScreenWidth()-16)));return std::max(1.f,std::min({166.f,float(GetScreenWidth()-16),float(GetScreenHeight()-100)}));}
 float height()const{if(eleeveon::mobile::compactHud())return 34.f;return layout_.visible?width()+12.f:26.f;}
 Rectangle bounds()const{const float w=width(),h=height();return {8.f+selectedLayout().x*std::max(0.f,GetScreenWidth()-w-16.f),8.f+selectedLayout().y*std::max(0.f,GetScreenHeight()-h-16.f),w,h};}
 static void centre(const char* text,float x,float y,int size,Color color){DrawText(text,int(x-MeasureText(text,size)*.5f),int(y),size,color);}
public:
 void load(){layout_.load(config);compactLayout_.load(compactConfig);}
 // Called once per frame before other mouse handlers; capture lasts until release.
 bool input(bool available){if(eleeveon::mobile::active)return false;const bool compact=eleeveon::mobile::compactHud();if(lastCompact_!=compact){dragging_=captured_=false;lastCompact_=compact;}auto& layout=selectedLayout();const char* file=selectedConfig();if(!available){if(dragging_)layout.save(file);dragging_=captured_=false;return false;}if(IsKeyPressed(KEY_BACKSLASH)){layout.enabled=!layout.enabled;if(layout.enabled)layout.visible=true;layout.save(file);dragging_=captured_=false;}if(!layout.enabled)return false;const auto m=GetMousePosition();const auto r=bounds();const bool down=IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(m,r)){captured_=true;if(compact){dragging_=true;offset_={m.x-r.x,m.y-r.y};}else if(!layout.visible){layout.visible=true;layout.save(file);}else if(CheckCollisionPointRec(m,{r.x+r.width-26,r.y,26,25})){layout.visible=false;layout.save(file);}else if(m.y<=r.y+25){dragging_=true;offset_={m.x-r.x,m.y-r.y};}}
  if(dragging_&&down)layout.move(m.x-offset_.x-8,m.y-offset_.y-8,std::max(0.f,GetScreenWidth()-r.width-16.f),std::max(0.f,GetScreenHeight()-r.height-16.f));
  const bool consumed=captured_;if(!down){if(dragging_)layout.save(file);dragging_=captured_=false;}return consumed;
 }
 void draw(SpeedReading reading)const{
  if(eleeveon::mobile::active){if(!layout_.enabled||!reading.valid)return;int fs=std::clamp(GetScreenHeight()/28,14,22);const double val=speedValue(reading);const char* label=TextFormat(spaceSpeedUnits(reading.reference)?"%.2f %s":"%.0f %s",val,speedUnit(reading.reference));int w=MeasureText(label,fs)+20;int x=GetScreenWidth()/2-w/2;DrawRectangleRounded({float(x),8.f,float(w),float(fs+12)},.24f,4,{12,24,34,220});DrawText(label,x+10,14,fs,RAYWHITE);return;}
  if(eleeveon::mobile::compactHud()){if(!compactLayout_.enabled||!reading.valid)return;auto r=bounds();int fs=std::clamp(GetScreenHeight()/28,14,20);const auto label=TextFormat(spaceSpeedUnits(reading.reference)?"%.2f %s%s":"%.0f %s%s",speedValue(reading),speedUnit(reading.reference),reading.reverse?" R":"");DrawRectangleRounded(r,.24f,4,{12,24,34,220});centre(label,r.x+r.width*.5f,r.y+(r.height-fs)*.5f,fs,RAYWHITE);return;}
  if(!layout_.enabled)return;const Rectangle r=bounds();const Color bg{12,24,34,225},accent{102,208,239,255},muted{173,193,204,255};
  DrawRectangleRounded(r,.1f,6,bg);if(!layout_.visible){centre("SHOW SPEED",r.x+r.width*.5f,r.y+7,12,accent);return;}
  DrawRectangleRounded({r.x,r.y,r.width,25},.18f,4,{35,61,75,245});DrawText("SPEED | Drag",int(r.x+7),int(r.y+6),12,RAYWHITE);DrawText("-",int(r.x+r.width-19),int(r.y+3),18,RAYWHITE);
  const float cx=r.x+r.width*.5f,cy=r.y+25+(r.width-18)*.49f,rad=r.width*.39f;
  const double value=speedValue(reading),maximum=speedDialMaximum(reading),fraction=std::clamp(value/maximum,0.,1.);
  constexpr double pi=3.14159265358979323846;
  auto point=[&](double f,float radius){double a=(135.+270.*f)*pi/180.;return Vector2{cx+float(std::cos(a))*radius,cy+float(std::sin(a))*radius};};
  for(int i=0;i<36;++i){auto a=point(i/36.,rad),b=point((i+1)/36.,rad);DrawLineEx(a,b,3.f,(i+.5)/36.<=fraction?accent:Color{66,89,103,255});}
  for(int i=0;i<=12;++i){bool major=i%3==0;DrawLineEx(point(i/12.,rad-5),point(i/12.,rad-(major?15:10)),major?1.6f:1.f,muted);if(major){auto p=point(i/12.,rad-23);centre(TextFormat(maximum<10?"%.1f":"%.0f",maximum*i/12.),p.x,p.y-5,10,muted);}}
  DrawLineEx({cx,cy},point(fraction,rad-16),2.4f,accent);DrawCircleV({cx,cy},4,accent);
  const int valueFont=r.width>=135?24:18;centre(!reading.valid?"--":TextFormat(spaceSpeedUnits(reading.reference)?"%.2f":reading.reference==SpeedReference::Water||reading.reference==SpeedReference::Ferry||reading.reference==SpeedReference::Docking?"%.1f":"%.0f",value),cx,cy+rad*.28f,valueFont,RAYWHITE);
  centre(TextFormat("%s%s",speedUnit(reading.reference),reading.reverse?" | REV":""),cx,cy+rad*.28f+valueFont,11,accent);
  centre(speedReferenceName(reading.reference),cx,r.y+r.height-15,10,muted);
 }
};
}
