#pragma once
#include "raylib.h"
#include "eleeveon/engine/MobilePresentation.hpp"
#ifdef __ANDROID__
#include "AndroidRuntime.hpp"
#endif
#include "eleeveon/input/TouchRouter.hpp"
#include <array>
#include <cmath>
namespace eleeveon::mobile {
enum class Context { Title,Ground,Drive,Flight,Space,Map,Menu,Text };
#if defined(__ANDROID__) || defined(ELEEVEON_TOUCH_TEST)
inline input::TouchRouter router;
inline std::vector<input::TouchButton> buttons;
inline bool initialized=false; inline int extra=0;
inline std::vector<input::TouchPoint> worldTouches;
inline Context previous=Context::Title;
inline bool waitForRelease=false;
inline bool tiltDrive=false,tiltFlight=false,tiltInverted=false;
inline constexpr int tiltToggle=10001,tiltCenter=10002,tiltReverse=10003;

inline void cancelTouches(){router=input::TouchRouter{};worldTouches.clear();waitForRelease=true;}
inline void layout(Context c,int width,int height){
 buttons.clear();const float inset=float(safeEdge(width,height));float w=float(width)-2*inset,h=float(height)-2*inset,s=buttonSize(int(w),int(h)),g=s*.12f;
 auto add=[&](float x,float y,float bw,float bh,int k,const char* label,int ch=0){buttons.push_back({{x+inset,y+inset,bw,bh},k,label,ch});};
 auto row=[&](int n,int k,const char* label){add(g+n*(s+g),h-s-g,s,s,k,label);};
 const float right=w-s-g, bottom=h-s-g;
 if(extra&&c!=Context::Text){
  // Semantic actions instead of a desktop F-key keyboard. Second row is contextual.
  float kw=(w-7*g)/6.f,kh=s*.84f,top=h-4*(kh+g)-g;
  auto k=[&](int col,int r,int code,const char* label){add(g+col*(kw+g),top+r*(kh+g),kw,kh,code,label);};
  k(0,0,KEY_F1,"Help");k(1,0,KEY_F4,"Audio");k(2,0,KEY_F7,"Camera");k(3,0,KEY_N,"Sound");k(4,0,KEY_F10,"Graphics");k(5,0,KEY_F6,"Follow");
  if(c==Context::Flight){k(0,1,KEY_T,"Pace");k(1,1,KEY_O,"Park brake");k(2,1,KEY_H,"Guide");k(3,1,KEY_L,"Auto return");k(4,1,KEY_Y,"Engine");k(5,1,KEY_U,"Flaps");}
  else if(c==Context::Space){k(0,1,KEY_L,"Launch");k(1,1,KEY_B,"Return");k(2,1,KEY_J,"Dock");k(3,1,KEY_T,"Pace");k(4,1,KEY_Y,"Refuel");k(5,1,KEY_F8,"Telemetry");}
  else{k(0,1,KEY_F5,"Save");k(1,1,KEY_F9,"Load");k(2,1,KEY_R,"Recover");k(3,1,KEY_H,"Lights / help");k(4,1,KEY_Z,"Left signal");k(5,1,KEY_X,"Right signal");}
  if(c==Context::Drive||c==Context::Flight){
#ifdef __ANDROID__
   k(0,2,tiltToggle,!android::tiltAvailable()?"Tilt unavailable":(c==Context::Drive?tiltDrive:tiltFlight)?"Tilt on":"Tilt off");k(1,2,tiltCenter,"Centre tilt");k(2,2,tiltReverse,tiltInverted?"Tilt reversed":"Reverse tilt");
#else
   k(0,2,KEY_LEFT_SHIFT,"Modifier");k(1,2,KEY_LEFT_CONTROL,"Low / mod");k(2,2,KEY_E,"Use");
#endif
  }else{k(0,2,KEY_LEFT_SHIFT,"Modifier");k(1,2,KEY_LEFT_CONTROL,"Low / mod");k(2,2,KEY_E,"Use");}k(3,2,KEY_SPACE,"Action");k(4,2,KEY_ENTER,"Confirm");k(5,2,KEY_ESCAPE,"Back");
  k(0,3,KEY_W,"Ahead / power");k(1,3,KEY_S,"Back / power");k(2,3,KEY_LEFT,"Left");k(3,3,KEY_RIGHT,"Right");k(4,3,KEY_UP,"Up");k(5,3,input::TouchRouter::toggle,"Close actions");return;
 }
 if(c==Context::Text){
  static constexpr const char* letters[]={"Q","W","E","R","T","Y","U","I","O","P","A","S","D","F","G","H","J","K","L","Z","X","C","V","B","N","M"};
  static constexpr const char* nums[]={"1","2","3","4","5","6","7","8","9","0"};
  float kw=(w-11*g)/10.f,kh=std::min(s,h*.105f);float top=h-5*(kh+g)-g;
  auto key=[&](int col,int r,int k,const char* label,int ch=0){add(g+col*(kw+g),top+r*(kh+g),kw,kh,k,label,ch);};
  for(int i=0;i<10;++i)key(i,0,KEY_ONE+(i==9?-1:i),nums[i],c==Context::Text?nums[i][0]:0);
  for(int i=0;i<26;++i){int r=i<10?1:i<19?2:3,col=i<10?i:i<19?i-10:i-19;char ch=letters[i][0];key(col,r,KEY_A+ch-'A',letters[i],c==Context::Text?ch:0);}
  key(7,3,KEY_BACKSPACE,"Del");key(8,3,KEY_UP,"Up");key(9,3,KEY_DOWN,"Down");
  key(0,4,KEY_ESCAPE,"Back");key(1,4,KEY_TAB,"Map");key(2,4,KEY_LEFT,"Left");key(3,4,KEY_RIGHT,"Right");key(4,4,KEY_SPACE,"Space",c==Context::Text?' ':0);key(5,4,KEY_ENTER,"OK");key(6,4,KEY_MINUS,"-",'-');key(7,4,KEY_PERIOD,".",'.');key(8,4,KEY_COMMA,",",',');key(9,4,KEY_BACKSPACE,"Delete");return;
 }
 if(c==Context::Ground||c==Context::Drive||c==Context::Flight||c==Context::Space)add(right,bottom,s,s,input::TouchRouter::toggle,"Actions");
 if(c==Context::Title)return; // Title has its own single set of safe-area buttons.
 if(c==Context::Map){row(0,KEY_MINUS,"-");row(1,KEY_EQUAL,"+");row(2,KEY_F,"Find");row(3,KEY_HOME,"Me");row(4,KEY_G,"Globe");row(5,KEY_ESCAPE,"Back");return;}
 if(c==Context::Space){add(w*.25f,h*.17f,w*.50f,h*.34f,input::TouchRouter::camera,"");return;}
 if(c==Context::Menu){row(0,KEY_ESCAPE,"Back");row(1,KEY_UP,"Up");row(2,KEY_DOWN,"Down");row(3,KEY_LEFT,"Left");row(4,KEY_RIGHT,"Right");row(5,KEY_ENTER,"Confirm");return;}
 // Two thumbs can steer and use an action simultaneously. Flight throttle and pitch are distinct.
 auto at=[&](int col,int r,int k,const char* label){add(g+col*(s+g),bottom-r*(s+g),s,s,k,label);};
 at(0,0,KEY_A,c==Context::Flight?"Roll L":"Left");at(1,0,KEY_S,c==Context::Flight?"Power -":"Back");at(2,0,KEY_D,c==Context::Flight?"Roll R":"Right");at(1,1,KEY_W,c==Context::Flight?"Power +":"Ahead");
 auto rt=[&](int col,int r,int k,const char* label){add(right-col*(s+g),bottom-r*(s+g),s,s,k,label);};
 rt(1,0,KEY_E,"Use");rt(2,0,KEY_SPACE,c==Context::Ground?"Jump":"Brake");rt(3,0,KEY_F7,"View");
 // Map and Menu are drawn once by the game HUD. Quick access is inside Menu.
 if(c==Context::Flight){at(0,1,KEY_LEFT,"Yaw L");at(2,1,KEY_RIGHT,"Yaw R");at(0,2,KEY_DOWN,"Pitch -");at(1,2,KEY_UP,"Pitch +");at(2,2,KEY_Y,"Engine");rt(3,1,KEY_U,"Flaps");rt(3,2,KEY_L,"Land");rt(1,2,KEY_LEFT_SHIFT,"Shift");rt(2,2,KEY_J,"Assist");}
 else {at(0,1,KEY_LEFT_SHIFT,"Run");at(2,1,KEY_LEFT_CONTROL,"Low");}
 // Invisible world gesture area; UI and thumb buttons take precedence.
 add(w*.22f,h*.15f,w*.56f,h*.53f,input::TouchRouter::camera,"");
}
inline void begin(Context c){
 if(c!=previous){extra=0;previous=c;}
 layout(c,GetScreenWidth(),GetScreenHeight());std::vector<input::TouchPoint> points;
 for(int i=0;i<GetTouchPointCount();++i){int id=GetTouchPointId(i);auto p=GetTouchPosition(i);if(id>=0)points.push_back({id,p.x,p.y});}
 if(waitForRelease){if(points.empty())waitForRelease=false;points.clear();}
 router.update(points,buttons,int(c)*3+extra);initialized=true;
 worldTouches.clear();for(auto p:points)if(router.worldContact(p.id))worldTouches.push_back(p);
 if(c!=Context::Text&&router.pressed(input::TouchRouter::toggle))extra=(extra+1)%2;
#ifdef __ANDROID__
 if(router.pressed(tiltToggle)&&android::tiltAvailable()){if(c==Context::Drive)tiltDrive=!tiltDrive;else if(c==Context::Flight)tiltFlight=!tiltFlight;}
 if(router.pressed(tiltCenter))android::recenterTilt();
 if(router.pressed(tiltReverse)){tiltInverted=!tiltInverted;android::recenterTilt();}
 tiltDirection=tiltInverted?-1.f:1.f;
 android::setTiltActive(extra==0&&((c==Context::Drive&&tiltDrive)||(c==Context::Flight&&tiltFlight)));
#endif
}
inline void draw(Context c){layout(c,GetScreenWidth(),GetScreenHeight());for(auto b:buttons){if(!b.label||!*b.label)continue;Rectangle r{b.rect.x,b.rect.y,b.rect.w,b.rect.h};DrawRectangleRounded(r,.18f,4,router.down(b.key)?Color{61,131,149,230}:Color{16,32,43,190});int fs=std::max(10,int(r.height*.24f));while(fs>10&&MeasureText(b.label,fs)>r.width-4)--fs;DrawText(b.label,int(r.x+(r.width-MeasureText(b.label,fs))/2),int(r.y+(r.height-fs)/2),fs,RAYWHITE);}}
inline bool keyDown(int k){return ::IsKeyDown(k)||router.down(k);}
inline bool keyPressed(int k){return ::IsKeyPressed(k)||router.pressed(k);}
inline bool mouseDown(int b){if(!initialized)return ::IsMouseButtonDown(b);if(b==MOUSE_BUTTON_LEFT)return router.pointerDown();if(b==MOUSE_BUTTON_RIGHT)return router.cameraDown();return ::IsMouseButtonDown(b);}
inline bool mousePressed(int b){if(!initialized)return ::IsMouseButtonPressed(b);if(b==MOUSE_BUTTON_LEFT)return router.pointerPressed();if(b==MOUSE_BUTTON_RIGHT)return false;return ::IsMouseButtonPressed(b);}
inline bool mouseReleased(int b){return initialized&&b==MOUSE_BUTTON_LEFT?router.pointerReleased() : ::IsMouseButtonReleased(b);}
inline Vector2 mousePosition(){return initialized?Vector2{router.x(),router.y()} : ::GetMousePosition();}
inline Vector2 mouseDelta(){return initialized?Vector2{router.dx()*(router.cameraDown()?1.6f:1.f),router.dy()*(router.cameraDown()?1.6f:1.f)} : ::GetMouseDelta();}
inline int touchCount(){return initialized?int(worldTouches.size()): ::GetTouchPointCount();}
inline int touchId(int i){return !initialized? ::GetTouchPointId(i):(i>=0&&i<int(worldTouches.size())?worldTouches[i].id:-1);}
inline Vector2 touchPosition(int i){return !initialized? ::GetTouchPosition(i):(i>=0&&i<int(worldTouches.size())?Vector2{worldTouches[i].x,worldTouches[i].y}:Vector2{-10000,-10000});}
inline int charPressed(){int c=router.popChar();return c?c : ::GetCharPressed();}
#else
inline void begin(Context){} inline void draw(Context){} inline void cancelTouches(){}
#endif
}
#if defined(__ANDROID__) || defined(ELEEVEON_TOUCH_TEST)
// Only the production game's Android compilation uses these adapters. Raylib itself is unchanged.
#define IsKeyDown(k) ::eleeveon::mobile::keyDown(k)
#define IsKeyPressed(k) ::eleeveon::mobile::keyPressed(k)
#define IsMouseButtonDown(b) ::eleeveon::mobile::mouseDown(b)
#define IsMouseButtonPressed(b) ::eleeveon::mobile::mousePressed(b)
#define IsMouseButtonReleased(b) ::eleeveon::mobile::mouseReleased(b)
#define GetMousePosition() ::eleeveon::mobile::mousePosition()
#define GetMouseDelta() ::eleeveon::mobile::mouseDelta()
#define GetCharPressed() ::eleeveon::mobile::charPressed()
#endif

#if defined(__ANDROID__) || defined(ELEEVEON_TOUCH_TEST)
#define GetTouchPointCount() ::eleeveon::mobile::touchCount()
#define GetTouchPointId(i) ::eleeveon::mobile::touchId(i)
#define GetTouchPosition(i) ::eleeveon::mobile::touchPosition(i)
#endif
