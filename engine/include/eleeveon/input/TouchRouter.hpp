#pragma once
#include <algorithm>
#include <vector>
#include <iterator>
namespace eleeveon::input {
struct TouchPoint { int id; float x,y; };
struct TouchRect { float x,y,w,h; bool contains(float a,float b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;} };
struct TouchButton { TouchRect rect; int key; const char* label; int character=0; };
// Capture each finger at contact onset; sliding off a button cannot click the world.
// Nonnegative bindings are virtual keys; negative bindings are controller commands.
class TouchRouter {
 struct Capture {int id, binding, character, context; float x,y;};
 std::vector<Capture> captures_;
 std::vector<int> held_, pressed_, chars_;
 int pointerId_=-1, cameraId_=-1;
 bool pointerDown_=false, pointerPress_=false, pointerRelease_=false, cameraDown_=false;
 float x_=-10000,y_=-10000,dx_=0,dy_=0,cameraDx_=0,cameraDy_=0;
public:
 static constexpr int pointer=-1, camera=-2, toggle=-3, ignored=-4, secondary=-5;
 void update(const std::vector<TouchPoint>& points,const std::vector<TouchButton>& buttons,int context){
  auto oldHeld=held_; held_.clear();pressed_.clear();chars_.clear();pointerPress_=pointerRelease_=false;dx_=dy_=cameraDx_=cameraDy_=0;
  auto exists=[&](int id){return std::any_of(points.begin(),points.end(),[&](auto p){return p.id==id;});};
  if(pointerId_!=-1&&!exists(pointerId_)){pointerId_=-1;pointerRelease_=pointerDown_;pointerDown_=false;}
  if(cameraId_!=-1&&!exists(cameraId_)){cameraId_=-1;cameraDown_=false;}
  captures_.erase(std::remove_if(captures_.begin(),captures_.end(),[&](auto c){return !exists(c.id);}),captures_.end());
  for(auto p:points){
   auto it=std::find_if(captures_.begin(),captures_.end(),[&](auto c){return c.id==p.id;});
   bool fresh=it==captures_.end();
   if(fresh){int binding=pointer,character=0;for(auto b:buttons)if(b.rect.contains(p.x,p.y)){binding=b.key;character=b.character;break;}
    if(binding==pointer&&pointerId_!=-1)binding=secondary;
    if(binding==camera&&cameraId_!=-1)binding=ignored;
    captures_.push_back({p.id,binding,character,context,p.x,p.y});it=std::prev(captures_.end());
    if(binding==pointer){pointerId_=p.id;pointerPress_=pointerDown_=true;x_=p.x;y_=p.y;}
    if(binding==camera){cameraId_=p.id;cameraDown_=true;}
   }
   if(it->context!=context){if(it->binding==pointer&&pointerId_==p.id){pointerId_=-1;pointerDown_=false;}if(it->binding==camera&&cameraId_==p.id){cameraId_=-1;cameraDown_=false;}it->binding=ignored;}
   if(it->binding==pointer&&pointerId_==p.id){if(!fresh){dx_=p.x-x_;dy_=p.y-y_;}x_=p.x;y_=p.y;}
   if(it->binding==camera&&cameraId_==p.id&&!fresh){cameraDx_=p.x-it->x;cameraDy_=p.y-it->y;}
   if(it->binding>=0||it->binding==toggle){if(std::find(held_.begin(),held_.end(),it->binding)==held_.end())held_.push_back(it->binding);if(fresh&&std::find(oldHeld.begin(),oldHeld.end(),it->binding)==oldHeld.end()&&std::find(pressed_.begin(),pressed_.end(),it->binding)==pressed_.end())pressed_.push_back(it->binding);}
   if(fresh&&it->character)chars_.push_back(it->character);
   it->x=p.x;it->y=p.y;
  }
  if(!pointerDown_&&!pointerRelease_)x_=y_=-10000;
 }
 bool worldContact(int id)const{return std::any_of(captures_.begin(),captures_.end(),[&](auto c){return c.id==id&&(c.binding==pointer||c.binding==secondary);});}
 bool down(int k)const{return std::find(held_.begin(),held_.end(),k)!=held_.end();}
 bool pressed(int k)const{return std::find(pressed_.begin(),pressed_.end(),k)!=pressed_.end();}
 int popChar(){if(chars_.empty())return 0;int c=chars_.front();chars_.erase(chars_.begin());return c;}
 bool pointerDown()const{return pointerDown_;} bool pointerPressed()const{return pointerPress_;} bool pointerReleased()const{return pointerRelease_;} bool cameraDown()const{return cameraDown_;}
 float x()const{return x_;} float y()const{return y_;} float dx()const{return cameraDown_?cameraDx_:dx_;} float dy()const{return cameraDown_?cameraDy_:dy_;}
};
}
