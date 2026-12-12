#include "labadi/Environment.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace labadi {
namespace {
unsigned hash(unsigned x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
float unit(unsigned x){return float(hash(x)%10000)/10000.f;}
Color color(int r,int g,int b,int a=255){return Color{(unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a};}
void tree(float x,float y,float scale,int variant){
 DrawEllipse(int(x),int(y+scale*4),int(scale*14),int(scale*5),color(30,53,30,60));
 DrawRectangle(int(x-scale*3),int(y-scale*13),int(scale*6),int(scale*18),color(97,70,43));
 Color leaf=variant==1?color(82,122,48):variant==2?color(43,107,64):color(73,139,72);
 DrawCircleV({x,y-scale*18},scale*15,leaf);
 DrawCircleV({x-scale*7,y-scale*20},scale*10,color(58,117,58));
}
void building(const WorldObject&o){
 const float s=o.size,x=o.position.x,y=o.position.y;
 const bool tall=o.style=="tower", shop=o.style=="shop", hut=o.style=="hut";
 const float w=(tall?72:hut?58:96)*s, h=(tall?130:hut?55:75)*s;
 DrawRectangleRec({x-w/2,y-h,w,h},tall?color(169,186,194):hut?color(174,124,77):shop?color(208,166,113):color(194,171,133));
 if(hut)DrawTriangle({x-w*.65f,y-h},{x+w*.65f,y-h},{x,y-h-34*s},color(127,80,47));
 else DrawRectangleRec({x-w/2-5*s,y-h-8*s,w+10*s,11*s},tall?color(67,100,118):color(117,78,68));
 if(tall){for(int i=0;i<3;i++)for(int j=0;j<6;j++)DrawRectangle(int(x-w/2+10*s+i*22*s),int(y-h+13*s+j*18*s),int(12*s),int(10*s),color(73,127,147));}
 else {DrawRectangleRec({x-w*.3f,y-h*.66f,w*.2f,h*.22f},color(70,121,139));DrawRectangleRec({x+w*.1f,y-29*s,w*.24f,29*s},color(80,70,62));}
}
void road(const WorldObject&o){
 float x=o.position.x,y=o.position.y,len=std::max(100.f,850.f*o.size);
 bool vertical=o.style.find("vertical")!=std::string::npos;
 bool dual=o.style.find("dual")!=std::string::npos;
 bool curved=o.style.find("curve")!=std::string::npos;
 float thickness=dual?112.f:54.f;
 if(curved){
  for(int k=0;k<40;k++){
   float x0=x+len*k/40.f, x1=x+len*(k+1)/40.f;
   float y0=y+95.f*std::sin(k*.11f),y1=y+95.f*std::sin((k+1)*.11f);
   DrawLineEx({x0,y0},{x1,y1},thickness,color(89,99,101));
  }
 }else{
  if(vertical){DrawRectangleRec({x-thickness/2,y,thickness,len},color(89,99,101));
   for(float t=y+15;t<y+len;t+=90)DrawRectangle(int(x-2),int(t),4,43,color(231,221,174));}
  else{DrawRectangleRec({x,y-thickness/2,len,thickness},color(89,99,101));
   for(float t=x+15;t<x+len;t+=90)DrawRectangle(int(t),int(y-2),43,4,color(231,221,174));}
 }
}
void object(const WorldObject&o){
 float x=o.position.x,y=o.position.y,s=o.size;
 if(o.type=="road")road(o);
 else if(o.type=="tree")tree(x,y,s,o.style=="savannah"?1:o.style=="forest"?2:0);
 else if(o.type=="building")building(o);
 else if(o.type=="animal"){
  Color fur=o.style=="goat"?color(229,227,214):o.style=="cow"?color(135,92,72):color(168,135,89);
  DrawEllipse(int(x),int(y),int(20*s),int(10*s),fur);
  DrawCircleV({x+17*s,y-5*s},7*s,fur);
  for(int k=-1;k<=1;k+=2)DrawLineEx({x+k*9*s,y+6*s},{x+k*9*s,y+19*s},3*s,color(69,57,48));
 }else if(o.type=="vehicle"){
  DrawRectangleRounded({x-28*s,y-13*s,56*s,26*s},.25f,4,o.style=="bus"?color(233,183,75):color(80,122,166));
  DrawRectangleRec({x-13*s,y-11*s,23*s,21*s},color(183,216,220));
  DrawCircleV({x-18*s,y+14*s},5*s,color(36,42,46));DrawCircleV({x+18*s,y+14*s},5*s,color(36,42,46));
 }else if(o.type=="rock"){
  DrawEllipse(int(x),int(y),int(26*s),int(14*s),color(119,122,111));
 }else if(o.type=="water"){
  DrawCircleV({x,y},42*s,color(61,138,175));
 }
}
}
bool Environment::load(int area){
 area_=area;objects_.clear();
 static const char* files[]={"torman.csv","beach.csv","newsite.csv","park.csv"};
 std::ifstream in(std::string("assets/world/areas/")+files[std::clamp(area,0,3)]);
 if(!in)return false;
 std::string line;
 while(std::getline(in,line)){
  if(line.empty()||line[0]=='#'||line.rfind("type,",0)==0)continue;
  std::stringstream ss(line);std::string cells[6];int n=0;
  while(n<6&&std::getline(ss,cells[n],','))++n;
  if(n!=6)continue;
  try {WorldObject o;o.type=cells[0];o.style=cells[1];o.position={std::stof(cells[2]),std::stof(cells[3])};o.size=std::stof(cells[4]);o.label=cells[5];objects_.push_back(o);}catch(...){}
 }
 return true;
}
void Environment::draw(int area, Rectangle visible, float minutes)const{
 const Color earth=area==1?color(224,206,157):area==2?color(111,156,104):area==3?color(118,166,103):color(154,182,111);
 DrawRectangleRec({0,0,Width,Height},earth);
 // Coherent broad biome bands. No textures needed for the low-end prototype.
 if(area==1){DrawRectangleRec({0,0,Width,530},color(62,150,192));DrawRectangleRec({0,530,Width,190},color(232,209,155));}
 else if(area==2){DrawRectangleRec({0,0,Width,1000},color(57,111,80));DrawRectangleRec({2400,0,1200,Height},color(168,164,96));}
 else if(area==3){DrawRectangleRec({0,0,Width,1300},color(115,166,97));DrawRectangleRec({0,1300,Width,1300},color(178,170,104));}
 else{DrawRectangleRec({0,0,Width,750},color(130,171,106));DrawRectangleRec({2200,0,1400,Height},color(170,170,100));}
 // Terrain grain, spatially culled: grass tufts, scrubland, sand and forest.
 int sx=std::max(0,int(visible.x/84)-2),ex=std::min(44,int((visible.x+visible.width)/84)+2);
 int sy=std::max(0,int(visible.y/84)-2),ey=std::min(32,int((visible.y+visible.height)/84)+2);
 for(int cy=sy;cy<ey;cy++)for(int cx=sx;cx<ex;cx++){
  unsigned seed=unsigned(cx*131071+cy*7919+area*977);
  float x=cx*84+unit(seed)*70,y=cy*84+unit(seed+11)*70;
  if(area==1&&y<520)continue;
  if((area==2&&y<1000)||unit(seed+22)>.84f){
   if(unit(seed+12)>.37f)tree(x,y,.5f+unit(seed+8)*.35f,area==2?2:1);
  }else if(unit(seed+17)>.24f){
   DrawLineEx({x,y},{x-3,y-10},2,color(79,122,66,145));
   DrawLineEx({x,y},{x+4,y-8},2,color(82,134,74,145));
  }
 }
 // Data-driven road objects are drawn beneath buildings and characters.
 for(const auto&o:objects_){
  if(o.type!="road")continue;
  // The renderer itself clips to the viewport when using raylib.
  object(o);
 }
 for(const auto&o:objects_){
  if(o.position.x+150<visible.x||o.position.x-150>visible.x+visible.width||o.position.y+200<visible.y||o.position.y-200>visible.y+visible.height)continue;
  if(o.type!="road")object(o);
 }
 // Reference landmarks still belong to the shared World::areas model.
 (void)minutes;
}
void Environment::drawMap(int area,Rectangle bounds,Vector2 player)const{
 DrawRectangleRec(bounds,color(229,222,199));
 Rectangle inner{bounds.x+12,bounds.y+12,bounds.width-24,bounds.height-24};
 DrawRectangleRec(inner,area==1?color(218,199,147):area==2?color(107,150,103):color(152,175,111));
 if(area==1)DrawRectangleRec({inner.x,inner.y,inner.width,inner.height*.20f},color(62,150,192));
 else if(area==2)DrawRectangleRec({inner.x,inner.y,inner.width,inner.height*.40f},color(60,112,81));

 for(const auto&o:objects_){if(o.type!="building"&&o.type!="water"&&o.type!="road"&&o.type!="tree")continue;
  float px=inner.x+o.position.x/Width*inner.width,py=inner.y+o.position.y/Height*inner.height;
  if(o.type=="road"){float len=std::max(100.f,850.f*o.size);bool v=o.style.find("vertical")!=std::string::npos;DrawLineEx({px,py},{px+(v?0:len/Width*inner.width),py+(v?len/Height*inner.height:0)},2,color(80,90,91));}
  else if(o.type=="tree")DrawCircle(int(px),int(py),2,color(48,111,64));
  else DrawCircle(int(px),int(py),3,o.type=="building"?color(110,77,57):color(63,135,174));}
 DrawCircleV({inner.x+player.x/Width*inner.width,inner.y+player.y/Height*inner.height},7,color(236,55,54));
 DrawCircleLines(int(inner.x+player.x/Width*inner.width),int(inner.y+player.y/Height*inner.height),9,WHITE);
 DrawRectangleLinesEx(inner,2,color(57,68,59));
}

void Environment::drawMinimap(int area, Rectangle bounds, Vector2 player,float rotation,float arrow,float coverage) const {
 // Local, north-up camera. Unlike drawMap(), the player stays in the center.
 const float radius=530.f*coverage; // World units visible from the center to left/right.
 const float scale=bounds.width/(radius*2.f);
 const float cx=bounds.x+bounds.width*.5f, cy=bounds.y+bounds.height*.5f;
 auto X=[&](float x){return cx+(x-player.x)*scale;};
 auto Y=[&](float y){return cy+(y-player.y)*scale;};
 auto tint=[](int r,int g,int b,int a=255){return Color{(unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a};};
 DrawRectangleRounded(bounds,.07f,4,tint(19,30,37,235));
 Rectangle inner{bounds.x+5,bounds.y+5,bounds.width-10,bounds.height-10};
 BeginScissorMode(int(inner.x),int(inner.y),int(inner.width),int(inner.height));
 const Color base=area==1?tint(222,202,147):area==2?tint(117,159,114):area==3?tint(134,172,105):tint(162,181,120);
 DrawRectangleRec(inner,base);
 Camera2D mapCamera{};mapCamera.target={cx,cy};mapCamera.offset={cx,cy};mapCamera.zoom=1;mapCamera.rotation=rotation;BeginMode2D(mapCamera);
 // Biomes and coastlines use the same world-space coordinates as the scene.
 if(area==1){DrawRectangleRec({X(0),Y(0),Width*scale,530*scale},tint(69,153,190));DrawRectangleRec({X(0),Y(530),Width*scale,190*scale},tint(232,214,161));}
 else if(area==2){DrawRectangleRec({X(0),Y(0),Width*scale,1000*scale},tint(64,116,88));DrawRectangleRec({X(2400),Y(0),1200*scale,Height*scale},tint(176,166,100));}
 else if(area==3){DrawRectangleRec({X(0),Y(1300),Width*scale,1300*scale},tint(183,175,109));}
 else{DrawRectangleRec({X(2200),Y(0),1400*scale,Height*scale},tint(172,168,100));}
 // Map roads using *real* CSV placements, not fixed imaginary road positions.
 for(const auto& o:objects_){
  if(o.type!="road")continue;
  const float len=std::max(100.f,850.f*o.size);
  const float thick=(o.style.find("dual")!=std::string::npos?112.f:54.f)*scale;
  const bool vertical=o.style.find("vertical")!=std::string::npos;
  if(o.style.find("curve")!=std::string::npos){
   for(int k=0;k<40;k++){
    float a=float(k)/40.f, b=float(k+1)/40.f;
    DrawLineEx({X(o.position.x+len*a),Y(o.position.y+95.f*std::sin(k*.11f))},
               {X(o.position.x+len*b),Y(o.position.y+95.f*std::sin((k+1)*.11f))},
               std::max(3.f,thick),tint(87,94,98));
   }
  }else if(vertical) DrawRectangleRec({X(o.position.x)-thick*.5f,Y(o.position.y),thick,len*scale},tint(87,94,98));
  else DrawRectangleRec({X(o.position.x),Y(o.position.y)-thick*.5f,len*scale,thick},tint(87,94,98));
 }
 // Buildings, landmark-style vegetation and visible water sites.
 for(const auto& o:objects_){
  const float x=X(o.position.x),y=Y(o.position.y);
  if(std::hypot(x-cx,y-cy)>std::hypot(inner.width,inner.height)*.5f+20)continue;
  if(o.type=="building")DrawRectangle(int(x-3),int(y-4),7,8,tint(113,79,61));
  else if(o.type=="tree")DrawCircle(int(x),int(y),std::max(1.f,3.f*o.size),tint(48,111,64,175));
  else if(o.type=="water")DrawCircle(int(x),int(y),std::max(3.f,42.f*o.size*scale),tint(52,141,185));
 }
 // The location marker remains fixed while the world scrolls below it.
 EndMode2D();
 DrawCircleV({cx,cy},9,tint(245,251,245,230));
 auto point=[&](float x,float y){float a=arrow*.01745329252f;return Vector2{cx+x*std::cos(a)-y*std::sin(a),cy+x*std::sin(a)+y*std::cos(a)};};
 DrawTriangle(point(0,-9),point(-6,5),point(6,5),tint(218,55,55));
 EndScissorMode();
 DrawRectangleLinesEx(bounds,2,tint(233,235,218));
 DrawRectangleRounded({bounds.x+bounds.width-29,bounds.y+9,21,23},.17f,4,tint(18,36,41,180));
 Vector2 n{bounds.x+bounds.width-19,bounds.y+20};float a=rotation*.01745329252f;DrawLineEx(n,{n.x+9*std::sin(a),n.y-9*std::cos(a)},2,RAYWHITE);DrawText("N",int(n.x-4),int(n.y+2),10,RAYWHITE);
}
}
