#include "eleeveon/engine/MobilePresentation.hpp"
#include "rlgl.h"
#include "eleeveon/engine/RecoveryDestination.hpp"
#include "eleeveon/engine/BoosterWorld.hpp"
#include "eleeveon/engine/InlandTransportRoute.hpp"
#include "eleeveon/engine/UrbanDistricts.hpp"
#include "eleeveon/engine/RegionalSettlements.hpp"
#include "eleeveon/engine/HighwayAlignment.hpp"
#include "eleeveon/engine/SurfaceSafety.hpp"
#include "eleeveon/engine/MapCartography.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/CoastTriangulation.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include "labadi/Atlas.hpp"
#include "AtlasData.inl"
template class labadi::AtlasData<Vector2>;
#include "eleeveon/engine/RoadRouting.hpp"
#include "labadi/RoadNetwork.hpp"
#include "labadi/Physics.hpp"
#include "eleeveon/engine/Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstdint>

namespace labadi {
namespace {
Color c(int r,int g,int b,int a=255){return {(unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a};}
unsigned rnd(unsigned n){n^=n>>16;n*=0x7feb352dU;n^=n>>15;n*=0x846ca68bU;n^=n>>16;return n;}
float rnd01(unsigned n){return (rnd(n)%10000)/10000.f;}
void polygon(const std::vector<Vector2>&p,Color fill,Color border){
 if(p.size()<3)return;
 eleeveon::engine::Coast coast;for(auto v:p)coast.push_back({v.x,v.y});
 for(auto t:eleeveon::engine::triangulateCoast(coast)){auto a=p[t[0]],b=p[t[1]],d=p[t[2]]; if((b.x-a.x)*(d.y-a.y)-(b.y-a.y)*(d.x-a.x)>0)std::swap(b,d); DrawTriangle(a,b,d,fill);}
 for(size_t k=0;k<p.size();k++)DrawLineEx(p[k],p[(k+1)%p.size()],14, border);
}
void segment(Vector2 a,Vector2 b,float width,Color tint){DrawLineEx(a,b,width,tint);}
void route(const AtlasRoad&r){
 if(r.path.size()<2)return;
 if(r.kind=="rail_tunnel")return;
 std::vector<labadi::Vec2> control;for(auto q:r.path)control.push_back({q.x,q.y});
 auto smoothed=labadi::roads::roundedPath(control,7);
 std::vector<Vector2> path;for(auto q:smoothed)path.push_back({q.x,q.y});
 bool bridge=r.kind=="bridge";
 bool dual=r.kind=="dual"||r.kind=="motorway"||r.kind=="interchange"||bridge;
 bool gravel=r.kind=="gravel";
 float width=labadi::roads::widthFor(r.kind);
 for(size_t i=1;i<path.size();i++){
  Vector2 a=path[i-1],b=path[i];
  segment(a,b,width+10,bridge?c(201,200,187):c(126,122,110));
  segment(a,b,width,gravel?c(162,136,97):c(82,91,96));
  DrawCircleV(a,width*.5f,gravel?c(162,136,97):c(82,91,96));
  if(i+1==path.size())DrawCircleV(b,width*.5f,gravel?c(162,136,97):c(82,91,96));
  if(dual){segment(a,b,8,c(208,202,165));}
  else if(!gravel){
   float length=std::hypot(b.x-a.x,b.y-a.y);
   int n=int(length/80);
   for(int k=0;k<n;k++){
    float t0=(k+0.18f)/float(n),t1=(k+0.64f)/float(n);
    segment({a.x+(b.x-a.x)*t0,a.y+(b.y-a.y)*t0},
            {a.x+(b.x-a.x)*t1,a.y+(b.y-a.y)*t1},3,c(226,220,178));
   }
  }
  // Dual carriageways: physically separated traffic directions and lane markings.
  if(dual){
   float nx=-(b.y-a.y)/std::max(1.f,std::hypot(b.x-a.x,b.y-a.y));
   float ny=(b.x-a.x)/std::max(1.f,std::hypot(b.x-a.x,b.y-a.y));
   for(float offset:{-width*.27f,width*.27f}){
    Vector2 u{a.x+nx*offset,a.y+ny*offset},v{b.x+nx*offset,b.y+ny*offset};
    segment(u,v,3,c(228,222,201,185));
   }
  }
 }
}
void iconPlace(const AtlasPlace& p,bool detailed){
 Color fill=p.kind=="port"?c(80,127,164):p.kind=="airport"?c(103,112,125):p.kind=="station"?c(74,110,137):p.kind=="town"?c(153,106,82):p.kind=="industrial"?c(121,116,116):p.kind=="mountain"?c(69,111,75):c(164,116,74);
 DrawCircleV(p.position,detailed?26.f:59.f,fill);
 DrawCircleLines(int(p.position.x),int(p.position.y),detailed?30.f:64.f,c(239,230,204));
 if(detailed){
  DrawText(p.name.c_str(),int(p.position.x+37),int(p.position.y-17),33,c(25,48,44));
 }
}
}
void Atlas::draw(Rectangle visible,bool detailed,bool placeIcons)const{
 DrawRectangle(0,0,int(Width),int(Height),c(70,151,189));
 if(detailed&&sprites_&&sprites_->has("water")){
  int lx=std::max(0,int(std::floor(visible.x/256))*256),ly=std::max(0,int(std::floor(visible.y/256))*256);
  for(int yy=ly;yy<visible.y+visible.height&&yy<Height;yy+=256)for(int xx=lx;xx<visible.x+visible.width&&xx<Width;xx+=256)
   sprites_->rect("water",{float(xx),float(yy),256,256},{170,211,231,255});
 }

 // Deep-water variation, purely decorative and deterministic.
 for(int i=0;i<70;i++){
  float x=rnd01(i*71+3)*Width,y=rnd01(i*149+11)*Height;
  if(x>visible.x-200&&x<visible.x+visible.width+200&&y>visible.y-200&&y<visible.y+visible.height+200)
   DrawLineEx({x,y},{x+120,y},3,c(121,193,215,85));
 }
 for(size_t i=0;i<islands_.size();i++){
  Color land=i==0?c(154,189,124):i==1?c(164,179,110):c(198,189,130);
  polygon(islands_[i],land,c(220,210,150));
 }
 if(!detailed){
  struct Cell{Rectangle rect;Color color;};
  static const auto relief=[&]{
   using namespace eleeveon::engine;
   std::vector<Coast> coasts;for(const auto& island:islands_){Coast coast;for(auto p:island)coast.push_back({p.x,p.y});coasts.push_back(std::move(coast));}
   Terrain terrain(coasts);std::vector<Cell> cells;constexpr float step=200;
   for(float y=0;y<Height;y+=step)for(float x=0;x<Width;x+=step){Point2 p{x+step/2,y+step/2};bool land=false;for(const auto& coast:coasts)if(eleeveon::engine::inside(p,coast)){land=true;break;}if(!land)continue;
    float h=terrain.height(p);Color tint=h<.6f?c(219,207,155):h<8?c(156,184,115):h<22?c(113,153,92):h<45?c(143,145,102):h<70?c(167,151,119):c(205,192,166);
    if(naturalRegion(p.x,p.z).wetland>.25f && h>.6f && h<8.f)tint=c(112,145,105);
    cells.push_back({{x,y,step,step},tint});}
   return cells;
  }();
  auto first=std::lower_bound(relief.begin(),relief.end(),visible.y-200.f,[](const Cell& c,float y){return c.rect.y<y;});
  for(auto it=first;it!=relief.end()&&it->rect.y<=visible.y+visible.height;++it)if(CheckCollisionRecs(it->rect,visible))DrawRectangleRec(it->rect,it->color);
 }
 if(detailed&&sprites_){
  // Tile-based visual biomes, not hard-coded per-pixel texture sampling.
  int lx=std::max(0,int(std::floor(visible.x/256))*256),ly=std::max(0,int(std::floor(visible.y/256))*256);
  for(int yy=ly;yy<visible.y+visible.height&&yy<Height;yy+=256)for(int xx=lx;xx<visible.x+visible.width&&xx<Width;xx+=256){
   Vector2 a{float(xx+8),float(yy+8)},b{float(xx+248),float(yy+8)},d{float(xx+8),float(yy+248)},e{float(xx+248),float(yy+248)};
   if(!onLandOrBridge(a)||!onLandOrBridge(b)||!onLandOrBridge(d)||!onLandOrBridge(e))continue;
   const char* id=(xx>7300&&yy<3450)?"forest":(xx>9300&&yy>4350)?"savannah":(xx<2300&&yy>4700)?"dry_grass":(yy>7000)?"sand":(xx>10300&&yy<2600)?"rocky":"grass";
   sprites_->rect(id,{float(xx),float(yy),256,256},{245,247,238,255});
  }
 }

 // Biome zones deliberately preserve coast, upland forests, and savannah differentiation.
 for(int j=0;j<1900;j++){
  unsigned seed=unsigned(j*4711+91);
  float x=350+rnd01(seed)*12100,y=600+rnd01(seed+17)*7500;
  if(x<visible.x-95||x>visible.x+visible.width+95||y<visible.y-95||y>visible.y+visible.height+95)continue;
  if(!onLandOrBridge({x,y}))continue;
  bool woods=(x>7500&&y<3800)||(x<3100&&y<2200);
  bool savannah=(x>9100&&y>4400)||(x<2500&&y>5200);
  float radius=woods?37: savannah?20:25;
  Color leaf=woods?c(55,114,74):savannah?c(133,144,71):c(96,154,82);
  if(detailed&&sprites_&&sprites_->loadedCount()){
   const char* sprite=woods?(j%3==0?"rainforest":"mango"):savannah?(j%3==0?"baobab":"acacia"):(j%4==0?"palm":j%4==1?"neem":"shea");
   if(sprites_->has(sprite))sprites_->center(sprite,{x,y},radius*2.3f,radius*2.3f);
   else DrawCircle(int(x),int(y),radius,leaf);
  }else{DrawCircle(int(x),int(y),radius,leaf);if(detailed)DrawCircle(int(x-7),int(y-9),radius*.45f,c(49,119,69,130));}
 }
 // Ground-level roads first, elevated ramps next, and the major bridge last.
 for(int layer=0;layer<=2;layer++)for(const auto&r:roads_){
  if(r.level!=layer||r.kind=="rail_tunnel")continue;
  route(r);
  if(detailed&&sprites_&&r.kind!="bridge"){
   const char* id=(r.kind=="motorway")?"road_motorway":(r.kind=="dual"||r.kind=="interchange")?"road_dual":(r.kind=="gravel")?"road_gravel":"road_two";
   // Asphalt decals spaced out along actual curved path. Road topology stays procedural.
   for(size_t ri=1;ri<r.path.size();ri++){
    Vector2 a=r.path[ri-1],b=r.path[ri];float length=std::hypot(b.x-a.x,b.y-a.y);
    int n=int(length/190.f);
    for(int j=0;j<n;j++){
     float t=(j+.5f)/std::max(1,n);Vector2 center{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
     if(center.x<visible.x-160||center.y<visible.y-160||center.x>visible.x+visible.width+160||center.y>visible.y+visible.height+160)continue;
     float deg=std::atan2(b.y-a.y,b.x-a.x)*57.2957795f-90.f;
     sprites_->center(id,center,(r.kind=="motorway"?128.f:r.kind=="dual"?110.f:75.f),145.f,deg,{255,255,255,110});
    }
   }
  }
 }
 // Railway tunnel is drawn as a dashed underground connection only on the atlas map.
 // Buildings have persistent unique IDs, collision footprints and future 3D heights.
 // The current top-down renderer uses the original 2D sprites, not a new art pack.
 for(const auto&b:buildings_){
  Vector2 at=b.position;
  if(at.x<visible.x-165||at.x>visible.x+visible.width+165||at.y<visible.y-165||at.y>visible.y+visible.height+165)continue;
  const bool skyscraper=b.floors>=16;
  float spriteW=skyscraper?165.f:b.width*1.8f;
  float spriteH=skyscraper?193.f:b.depth*1.8f;
  if(detailed&&sprites_&&sprites_->has(b.visual.c_str())){
   if(skyscraper)DrawEllipse(int(at.x+7),int(at.y+b.depth*.36f),int(b.width*.8f),int(b.depth*.43f),c(31,47,57,70));
   sprites_->center(b.visual.c_str(),at,spriteW,spriteH);
  }else{
   Color wall=skyscraper?c(84,118,137):b.kind=="industrial"?c(143,148,149):c(193,147,107);
   DrawRectangleRec({at.x-b.width*.5f,at.y-b.depth*.5f,b.width,b.depth},wall);
   DrawRectangleLinesEx({at.x-b.width*.5f,at.y-b.depth*.5f,b.width,b.depth},3,c(65,76,78));
   if(skyscraper){for(int j=1;j<5;j++)DrawLineEx({at.x-b.width*.38f,at.y-b.depth*.5f+j*b.depth/5.f},{at.x+b.width*.38f,at.y-b.depth*.5f+j*b.depth/5.f},2,c(203,226,234));}
  }
 }
 if(placeIcons)for(const auto&p:places_)if(p.position.x>visible.x-140&&p.position.x<visible.x+visible.width+140&&p.position.y>visible.y-140&&p.position.y<visible.y+visible.height+140)iconPlace(p,detailed);
 if(detailed){
  // A small animated-independent crowd placeholder in public zones (not yet complete autonomous NPC AI).
  for(int i=0;i<30;i++){
   const auto&p=places_[i%places_.size()];
   if(p.kind=="mountain")continue;
   float x=p.position.x+std::cos(i*3.17f)* (90+i%5*31),y=p.position.y+std::sin(i*3.17f)*(90+i%5*31);
   if(x>visible.x&&x<visible.x+visible.width&&y>visible.y&&y<visible.y+visible.height){
    if(sprites_&&sprites_->has("resident2")){
     static const char* ppl[]={"resident2","resident3","resident4","resident5","resident6","vendor","visitor"};
     sprites_->character(ppl[i%7],{x,y},(i%4),int(GetTime()*3+i)%4,61.f);
    }else{DrawCircle(int(x),int(y-7),9,c(128+i%4*20,87+i%3*15,56));DrawRectangle(int(x-7),int(y),14,19,c(62+i%3*35,95+i%4*20,129+i%3*20));}
   }
  }
 }
 // World traffic: small moving sprites follow real atlas road polylines. Visual demo only;
 // these do not yet obey junction priority, signals, or NPC collision.
 if(detailed&&sprites_){
  const char* fleet[]={"taxi","sedan","trotro","bus","suv","truck","motorbike"};
  for(size_t ri=0;ri<roads_.size();ri++){
   const auto& r=roads_[ri];
   if(r.kind=="rail_tunnel"||r.kind=="gravel"||r.path.size()<2)continue;
   float total=0;for(size_t j=1;j<r.path.size();j++)total+=std::hypot(r.path[j].x-r.path[j-1].x,r.path[j].y-r.path[j-1].y);
   if(total<10)continue;
   for(int v=0;v<2;v++){
    float progress=std::fmod(float(GetTime())*(v?38.f:53.f)+float(ri*221+v*317),total);
    for(size_t j=1;j<r.path.size();j++){
     Vector2 a=r.path[j-1],b=r.path[j];float length=std::hypot(b.x-a.x,b.y-a.y);
     if(progress>length){progress-=length;continue;}
     float t=length>0?progress/length:0;Vector2 pos{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
     if(pos.x>visible.x-120&&pos.x<visible.x+visible.width+120&&pos.y>visible.y-120&&pos.y<visible.y+visible.height+120){
      float angle=std::atan2(b.y-a.y,b.x-a.x)*57.2957795f-90.f;
      sprites_->center(fleet[(ri+v)%7],pos,69,93,angle);
     }
     break;
    }
   }
  }
  // Wildlife appears in landscape-appropriate regions; animated frames, non-hostile demo.
  const char* fauna[]={"elephant","goat","dog"};
  for(int i=0;i<110;i++){
   float x=350+rnd01(unsigned(i*113+1723))*12100.f,y=630+rnd01(unsigned(i*293+141))*7700.f;
   if(x<visible.x-110||x>visible.x+visible.width+110||y<visible.y-110||y>visible.y+visible.height+110)continue;
   if(!onLandOrBridge({x,y}))continue;
   bool rural=(x>8500&&y>3900)||(x<3500&&y>4500);
   const char* which=rural?fauna[i%3]:"dog";
   if(sprites_->has(which))sprites_->animal(which,{x,y},int(GetTime()*2+i)%4,which==fauna[0]?108.f:56.f);
  }
  // Small coastal boats: decorative, modest deterministic movement.
  for(int i=0;i<10;i++){
   Vector2 pos{1700.f+i*1010.f,7050.f+std::sin(float(GetTime())*.12f+i)*130.f};
   if(onLandOrBridge(pos))continue;
   if(pos.x>visible.x-120&&pos.x<visible.x+visible.width+120&&pos.y>visible.y-120&&pos.y<visible.y+visible.height+120)
    sprites_->center(i%4==0?"ferry":"boat",pos,110,110,90);
  }
 }

}
static void drawFlightNav(const eleeveon::engine::FlightNavigation& f,Camera2D camera){
 using namespace eleeveon::engine;
 auto map=[](FlightNavPoint p){return Vector2{p.x/Terrain::scale,p.z/Terrain::scale};};
 float w=2.5f/camera.zoom;
 for(size_t i=1;i<f.trail.size();++i)DrawLineEx(map(f.trail[i-1]),map(f.trail[i]),w,SKYBLUE);
 if(!f.trail.empty())DrawLineEx(map(f.trail.back()),map(f.current),w,SKYBLUE);
 DrawCircleV(map(f.departure),5/camera.zoom,GOLD);
 auto a=map(f.approach()),b=map(f.threshold()),d=map(f.rollout());
 DrawLineEx(a,b,w,LIME);DrawLineEx(b,d,w,GREEN);DrawCircleV(a,5/camera.zoom,LIME);
 if(f.airborne){auto start=map(f.current);for(int i=0;i<16;i+=2){float t=i/16.f,u=(i+1)/16.f;DrawLineEx({start.x+(a.x-start.x)*t,start.y+(a.y-start.y)*t},{start.x+(a.x-start.x)*u,start.y+(a.y-start.y)*u},w,LIME);}}
}
static void flightMapLegend(Rectangle panel,const eleeveon::engine::FlightNavigation& f){
 auto a=f.approach();float dx=a.x-f.current.x,dz=a.z-f.current.z;
 float bearing=std::fmod(std::atan2(dx,-dz)*57.2957795f+360.f,360.f);
 DrawRectangleRec({panel.x+3,panel.y+panel.height-34,panel.width-6,31},Fade(BLACK,.8f));
 DrawText("Blue: trail  Green: approach",int(panel.x+6),int(panel.y+panel.height-31),10,RAYWHITE);
 DrawText(TextFormat("APP %03.0f deg / %.1f km",bearing,std::hypot(dx,dz)/1000.f),int(panel.x+6),int(panel.y+panel.height-17),11,LIME);
}
void Atlas::drawMap(Rectangle panel,Vector2 player,const eleeveon::engine::MapViewport& view,const eleeveon::engine::FlightNavigation* flight)const{
 if(eleeveon::mobile::active)rlDrawRenderBatchActive();
 DrawRectangleRec(panel,c(70,151,189));
 BeginScissorMode(int(panel.x),int(panel.y),int(panel.width),int(panel.height));
 Camera2D camera{};camera.offset={panel.x+panel.width/2.f,panel.y+panel.height/2.f};camera.target=view.initialized?Vector2{view.x,view.y}:Vector2{Width/2,Height/2};
 camera.zoom=view.scale(panel.width,panel.height,Width,Height);camera.rotation=view.rotation;
 auto extent=view.visibleHalfExtents(panel.width,panel.height,camera.zoom);
 struct MapNote{Vector2 pos;const char* label;};std::vector<MapNote> notes;
 BeginMode2D(camera);
 draw({camera.target.x-extent.x,camera.target.y-extent.y,2*extent.x,2*extent.y},false,false);
 // Screen-readable road hierarchy, independent of physical lane width.
 for(int layer=0;layer<=2;++layer)for(const auto& r:roads_)if(r.level==layer&&r.kind!="rail_tunnel"){
 bool major=r.kind=="motorway"||r.kind=="dual"||r.kind=="bridge";
 float w=(major?3.5f:r.kind=="arterial"?2.5f:1.2f)/camera.zoom;
 Color tint=r.kind=="bridge"?c(245,224,155):major?c(245,241,224):r.kind=="gravel"?c(170,145,105):c(205,204,190);
 for(size_t i=1;i<r.path.size();++i){DrawLineEx(r.path[i-1],r.path[i],w+1/camera.zoom,c(82,91,86));DrawLineEx(r.path[i-1],r.path[i],w,tint);}}
 for(const auto&r:roads_)if(r.kind=="rail_tunnel"){
  for(size_t i=1;i<r.path.size();i++){
   auto a=r.path[i-1],b=r.path[i];float len=std::hypot(b.x-a.x,b.y-a.y);int pieces=int(len/100);
   for(int k=0;k<pieces;k+=2){float t0=float(k)/pieces,t1=float(k+1)/pieces;
    DrawLineEx({a.x+(b.x-a.x)*t0,a.y+(b.y-a.y)*t0},{a.x+(b.x-a.x)*t1,a.y+(b.y-a.y)*t1},22,c(29,53,87));
   }
  }
 }
 if(!view.underground){using namespace eleeveon::engine;for(size_t i=1;i<resortFerryPath.size();++i){auto a=resortFerryPath[i-1],b=resortFerryPath[i];for(int k=0;k<12;k+=2){float t=k/12.f,u=(k+1)/12.f;DrawLineEx({a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t},{a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u},2/camera.zoom,SKYBLUE);}}for(auto q:resortLanding){DrawCircleV({q.x,q.z},7/camera.zoom,DARKBLUE);DrawCircleV({q.x,q.z},4/camera.zoom,RAYWHITE);}}
 if(view.underground){DrawRectangleRec({0,0,Width,Height},Fade(BLACK,.65f));for(const auto& road:roads_)if(road.kind=="road_tunnel"){for(size_t i=1;i<road.path.size();++i)DrawLineEx(road.path[i-1],road.path[i],4/camera.zoom,LIME);for(auto p:{road.path.front(),road.path.back()}){DrawCircleV(p,6/camera.zoom,LIME);notes.push_back({p,"Road approach"});}}for(int r=0;r<2;++r){const auto& path=r?eleeveon::engine::ancientPath:eleeveon::engine::subwayPath;Color col=r?GOLD:SKYBLUE;for(size_t i=1;i<path.size();++i)DrawLineEx({path[i-1].x,path[i-1].z},{path[i].x,path[i].z},3/camera.zoom,col);for(auto p:{path.front(),path.back()}){DrawCircleV({p.x,p.z},6/camera.zoom,col);notes.push_back({{p.x,p.z},r?"Ancient passage (survey)":"Rail alignment"});}}}
 if(!flight&&view.marked&&!view.underground){Vector2 dest{view.markerX,view.markerY};const auto& route=navigationRoute(player,dest);for(size_t i=1;i<route.size();++i)DrawLineEx({route[i-1].x,route[i-1].y},{route[i].x,route[i].y},3/camera.zoom,c(255,205,65));if(route.empty())notes.push_back({dest,"No connected road route"});DrawCircleV(dest,7/camera.zoom,c(255,205,65));}
 if(flight&&!view.underground)drawFlightNav(*flight,camera);
 DrawCircleV(player,8/camera.zoom,c(247,247,244));DrawCircleV(player,5/camera.zoom,c(214,55,53));
 EndMode2D();
 using namespace eleeveon::engine;
 MapBox bounds{panel.x+8,panel.y+72,panel.width-16,panel.height-108};
 std::vector<MapBox> occupied;
 auto pp=GetWorldToScreen2D(player,camera);occupied.push_back({pp.x-10,pp.y-10,20,20});
 if(view.marked){auto d=GetWorldToScreen2D({view.markerX,view.markerY},camera);occupied.push_back({d.x-10,d.y-10,20,20});}
 for(const auto& n:notes){auto q=GetWorldToScreen2D(n.pos,camera);MapBox r{};if(placeMapLabel(q.x,q.y,float(MeasureText(n.label,12)+8),18,bounds,occupied,r)){occupied.push_back(r);DrawRectangleRec({r.x,r.y,r.w,r.h},c(35,51,55,235));DrawText(n.label,int(r.x+4),int(r.y+3),12,RAYWHITE);}}
 if(!view.underground){
 for(int priority=0;priority<3;++priority)for(const auto& p:places_){
 int rank=(p.kind=="city"||p.kind=="mountain"||p.kind=="airport"||p.kind=="spaceport"||p.kind=="tunnel"||p.kind=="development")?0:(p.kind=="town"||p.kind=="port"||p.kind=="station"||p.kind=="campus")?1:2;
 if(rank!=priority||(rank==1&&view.zoom<(view.labelDensity==0?3.f:view.labelDensity==2?1.f:1.6f))||(rank==2&&view.zoom<(view.labelDensity==0?6.f:view.labelDensity==2?1.8f:3.f)))continue;
 auto q=GetWorldToScreen2D(p.position,camera);MapBox r{};int fs=rank==0?14:12;
 if(!placeMapLabel(q.x,q.y,float(MeasureText(p.name.c_str(),fs)+8),float(fs+6),bounds,occupied,r))continue;
 occupied.push_back(r);DrawCircleV(q,4,c(35,65,65));
 DrawRectangleRec({r.x,r.y,r.w,r.h},c(242,240,225,235));DrawText(p.name.c_str(),int(r.x+4),int(r.y+3),fs,c(26,47,46));
 }}
 DrawRectangleRec({panel.x,panel.y,panel.width,28},c(35,51,55,235));
 DrawText(view.underground?"ZEVOTU / UNDERGROUND":"ZEVOTU / SURFACE",int(panel.x+10),int(panel.y+7),14,RAYWHITE);
 Vector2 north{panel.x+panel.width-28,panel.y+14};auto dir=mapRotate({0,-10},view.rotation);
 DrawLineEx(north,{north.x+dir.x,north.y+dir.y},2,RAYWHITE);DrawCircleV({north.x+dir.x,north.y+dir.y},2,RAYWHITE);
 DrawText("N",int(north.x-20),int(north.y-6),12,RAYWHITE);
 DrawRectangleRec({panel.x,panel.y+panel.height-30,panel.width,30},c(35,51,55,235));
 float meters=mapScaleMeters(85,camera.zoom),pixels=meters*10*camera.zoom;float sx=panel.x+12,sy=panel.y+panel.height-8;
 DrawLineEx({sx,sy},{sx+pixels,sy},2,RAYWHITE);DrawText(TextFormat("%.0f m",meters),int(sx),int(sy-15),12,RAYWHITE);
 if(panel.width>400)DrawText(view.underground?"Green: road tunnel   Blue: rail   Gold: ancient":"White: highway   Gold: bridge / route   Tan: local",int(panel.x+110),int(panel.y+panel.height-21),12,RAYWHITE);
 if(flight&&!view.underground)flightMapLegend(panel,*flight);
 EndScissorMode();
 DrawRectangleLinesEx(panel,3,c(231,237,228));
}
void Atlas::drawMinimap(Rectangle panel,Vector2 player,float rotation,float arrow,float coverage,const eleeveon::engine::MapViewport& view,const eleeveon::engine::FlightNavigation* flight)const{
 if(eleeveon::mobile::active)rlDrawRenderBatchActive();
 DrawRectangleRec(panel,c(70,151,189));
 BeginScissorMode(int(panel.x)+2,int(panel.y)+2,int(panel.width)-4,int(panel.height)-4);
 Camera2D camera{};camera.target=player;camera.offset={panel.x+panel.width*.5f,panel.y+panel.height*.5f};camera.zoom=.17f*panel.width/216.f/coverage;camera.rotation=rotation;
 BeginMode2D(camera);
 float rx=std::hypot(panel.width,panel.height)/(camera.zoom*2),ry=rx;
 draw({player.x-rx,player.y-ry,rx*2,ry*2},false,false);
 if(!flight&&view.marked){Vector2 dest{view.markerX,view.markerY};const auto& route=navigationRoute(player,dest);for(size_t i=1;i<route.size();++i)DrawLineEx({route[i-1].x,route[i-1].y},{route[i].x,route[i].y},3/camera.zoom,c(255,205,65));if(route.empty())DrawText("No connected road route",int(dest.x),int(dest.y),int(14/camera.zoom),MAROON);DrawCircleV(dest,7/camera.zoom,c(255,205,65));}
 if(flight)drawFlightNav(*flight,camera);
 for(const auto& p:places_)if(std::abs(p.position.x-player.x)<rx&&std::abs(p.position.y-player.y)<ry)DrawCircleV(p.position,3.f/camera.zoom,p.kind=="campus"?GOLD:DARKGREEN);
 if(eleeveon::mobile::active)rlDrawRenderBatchActive();
 EndMode2D();EndScissorMode();
 if(flight)flightMapLegend(panel,*flight);
 Vector2 mid{panel.x+panel.width/2,panel.y+panel.height/2};
 DrawCircleV(mid,10,c(245,243,235));
 auto point=[&](float x,float y){float a=arrow*.01745329252f;return Vector2{mid.x+x*std::cos(a)-y*std::sin(a),mid.y+x*std::sin(a)+y*std::cos(a)};};
 DrawTriangle(point(0,-9),point(-6,5),point(6,5),c(223,53,53));
 DrawRectangleLinesEx(panel,2,c(237,241,228));
 Vector2 n{panel.x+panel.width-23,panel.y+23};float a=rotation*.01745329252f;DrawLineEx(n,{n.x+12*std::sin(a),n.y-12*std::cos(a)},2,RAYWHITE);DrawText("N",int(n.x-4),int(n.y+3),12,RAYWHITE);
}
}
