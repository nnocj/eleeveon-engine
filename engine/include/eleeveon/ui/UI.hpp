#pragma once
#include "eleeveon/graphics/Draw.hpp"
#include "eleeveon/platform/Window.hpp"
#include <string>
#include <vector>
namespace eleeveon::ui {
struct Rect {double x=0,y=0,w=0,h=0;bool contains(double px,double py)const;};
// A vertical layout using logical pixels. Widgets use stable, unique IDs.
class Column {
 Rect area_; double y_,gap_;
public:
 explicit Column(Rect area,double padding=12,double gap=8);
 Rect next(double height);
};
struct Theme {graphics::Color panel{32,44,58,255},text{235,242,250,255},normal{55,76,96,255},hover{70,103,132,255},active{38,133,190,255},focus{245,188,75,255};};
void text(graphics::DrawList&,const graphics::Matrix&,double x,double y,std::string_view,graphics::Color,double scale=2);
class Context {
 double x_=-1,y_=-1,pressX_=0,pressY_=0,releaseX_=0,releaseY_=0; bool down_=false,pressed_=false,released_=false,cancelled_=false,activate_=false; int tab_=0,adjust_=0;
 std::string captured_,focused_; std::vector<std::string> previous_,current_;
 graphics::DrawList* list_=nullptr;graphics::Matrix screen_{};Theme theme_;
 bool registerControl(const std::string& id,Rect r); bool click(const std::string& id,Rect r); void frame(Rect r,graphics::Color c); void outline(Rect r);
public:
 explicit Context(Theme theme={}):theme_(theme){}
 void begin(graphics::DrawList&,int width,int height,const std::vector<platform::WindowEvent>& events);
 void end();
 void panel(Rect r); void label(Rect r,std::string_view value,double scale=2);
 bool button(const std::string& id,Rect r,std::string_view value);
 bool checkbox(const std::string& id,Rect r,std::string_view label,bool& value);
 bool slider(const std::string& id,Rect r,double& value,double min,double max,double step);
 const std::string& focused()const{return focused_;}
};
}
