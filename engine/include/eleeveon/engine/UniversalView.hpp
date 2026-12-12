#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "Interplanetary.hpp"
#include "SpaceNavigation.hpp"
#include "CelestialPopulation.hpp"
#include "TransferVisual.hpp"
#include "UniversalNavigationModel.hpp"
#include "NavigationSatellites.hpp"
#include "raylib.h"
#include <array>
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct UniversalView {
 float yaw=.4f,pitch=.85f,zoom=1; bool paths=false,labels=true; int focus=-1; Vector3 pan{}; int lastLevel=-1; bool followCraft=false; Vector3 tracked{};
 static Vector3 point(Vec p){return {float(p.x),float(p.y),float(p.z)};}
 static Vector3 systemPoint(int i,double days){return point(systemPlanetPosition(i,days));}
 static Vector3 localPoint(Vec p,double radius){return point(p*(8./radius));}
 static int displayLevel(int level,const Transfer& t,const TransferExecution& e){
  // During cruise the system or moon map stays meaningful at every zoom.
  if(t.active&&e.trajectory.centre==-1)return 0;
  if(t.active&&e.trajectory.centre==2&&level!=0)return 2;
  return level;
 }
 static int localBody(const Transfer& t,const TransferExecution& e){return t.arrived&&e.parking.valid&&!e.homeward?t.destination:2;}
 static Vector3 craftPoint(int level,double days,const Flight& f,const Transfer& t,const TransferExecution& e){
  if(level==0)return point(systemCraftPosition(f,days,t,e));
  if(level==2&&(localBody(t,e)==2||localBody(t,e)==7))return point(lunarMapCraft(f,days,t,e,24.));
  int body=localBody(t,e);return localPoint(body==2?f.p:e.parking.p,celestial[body].radius);
 }
 void translate(float x,float y){const float sy=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch);pan.x+=x*cy-y*sp*sy;pan.y+=y*cp;pan.z-=x*sy+y*sp*cy;}
 Camera3D camera(int level,double days,Vector3 craft)const{
  Camera3D c{};c.target=level==0&&focus>=0?systemPoint(focus==7?2:focus,days):Vector3{0,0,0};if(followCraft)c.target=craft;
  c.target.x+=pan.x;c.target.y+=pan.y;c.target.z+=pan.z;float d=(level==0?260.f:level==2?72.f:32.f)/zoom;
  c.position={c.target.x+d*std::cos(pitch)*std::sin(yaw),c.target.y+d*std::sin(pitch),c.target.z+d*std::cos(pitch)*std::cos(yaw)};c.up={0,1,0};c.fovy=45;c.projection=CAMERA_PERSPECTIVE;return c;
 }
 void update(int level,double days,int& target,const Flight& flight,const Transfer& transfer,const TransferExecution& execution){
  level=displayLevel(level,transfer,execution);tracked=craftPoint(level,days,flight,transfer,execution);
  if(IsKeyPressed(KEY_F3)){followCraft=!followCraft;pan={};}
  if(lastLevel!=level){pan={};focus=-1;lastLevel=level;}
  float dt=std::min(GetFrameTime(),.1f),distance=(level==0?260.f:level==2?72.f:32.f)/zoom,speed=distance*.65f*dt;
  translate((int(IsKeyDown(KEY_RIGHT))-int(IsKeyDown(KEY_LEFT)))*speed,(int(IsKeyDown(KEY_UP))-int(IsKeyDown(KEY_DOWN)))*speed);
  if(IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)){auto d=GetMouseDelta();const float units=2*distance*std::tan(22.5f*float(pi)/180)/std::max(1,GetScreenHeight());translate(-d.x*units,d.y*units);}
  if(IsKeyPressed(KEY_O))paths=!paths;
  // Y is refuelling throughout the aerospace interface; use I for map labels.
  if(IsKeyPressed(KEY_I))labels=!labels;
  if(IsKeyPressed(KEY_HOME)){zoom=1;focus=-1;followCraft=false;pan={};yaw=.4f;pitch=.85f;}
  if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){auto d=GetMouseDelta();yaw=std::remainder(yaw-d.x*.006f,6.2831853f);pitch=std::clamp(pitch+d.y*.006f,-1.48f,1.48f);}
  zoom=std::clamp(zoom*std::pow(1.18f,GetMouseWheelMove()),.25f,20.f);
  if(level==0&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){auto c=camera(level,days,tracked);auto m=GetMousePosition();float best=22;int hit=-1;for(int i=0;i<bodyCount;++i){auto q=GetWorldToScreen(i==7?point(systemMoonPosition(days,transfer,execution)):systemPoint(i,days),c);float d=std::hypot(q.x-m.x,q.y-m.y);if(d<best){best=d;hit=i;}}if(hit>=0)target=hit;}
 }
 void draw(int level,double days,int target,const Flight& flight,const Transfer& transfer,const TransferExecution& execution,const Navigation& nav,double gpsEpoch=-1.)const{
  level=displayLevel(level,transfer,execution);auto craft=craftPoint(level,days,flight,transfer,execution);auto c=camera(level,days,craft);
  std::array<Vector3,bodyCount+3> points{};std::array<const char*,bodyCount+3> names{};int count=0;
  auto mark=[&](Vector3 p,const char* n){if(count<int(points.size())){points[count]=p;names[count++]=n;}};
  auto ring=[](Vector3 centre,float radius,Color color){for(int j=0;j<96;++j){float t=float(2*pi*j/96),u=float(2*pi*(j+1)/96);DrawLine3D({centre.x+radius*std::cos(t),centre.y,centre.z+radius*std::sin(t)},{centre.x+radius*std::cos(u),centre.y,centre.z+radius*std::sin(u)},color);}};
  auto body=localBody(transfer,execution);bool moonOverview=level==2&&(body==2||body==7);
  BeginMode3D(c);
  if(level==0){
   DrawSphereEx({0,0,0},1.4f,12,20,GOLD);mark({0,0,0},stellarName);
   for(int i:planetOrder){auto p=systemPoint(i,days);float r=float(.24+.35*std::sqrt(celestial[i].radius/celestial[2].radius));transferPlanetMesh(i,p,r,days);mark(p,bodies[i].name);if(paths)ring({0,0,0},float(norm(systemPlanetPosition(i,days))),DARKGRAY);}
   auto moon=point(systemMoonPosition(days,transfer,execution));transferPlanetMesh(7,moon,.22f,days);mark(moon,"Lumera");if(paths||lunarTransfer(transfer,execution))ring(systemPoint(2,days),2.8f,GRAY);
  }else if(moonOverview){
   transferPlanetMesh(2,{0,0,0},4.f,days);mark({0,0,0},"Zevotu");auto moon=point(moonMapPosition(days,transfer,execution));transferPlanetMesh(7,moon,1.09f,days);mark(moon,"Lumera");ring({0,0,0},24.f,DARKGRAY);
  }else{
   transferPlanetMesh(body,{0,0,0},8,days);mark({0,0,0},body==7?"Lumera":bodies[body].name);
   if(body==2){if(paths){double epoch=gpsEpoch>=0?gpsEpoch:days*86400.;for(int id=0;id<navigation::satelliteCount;++id){auto q=localPoint(navigation::satellitePosition(flight.planet,id,epoch),flight.planet.radius);DrawSphereEx(q,.15f,5,6,LIME);}}if(flight.station.active){auto q=localPoint(flight.station.p,flight.planet.radius);DrawSphereEx(q,.1f,6,8,ORANGE);mark(q,"Station");}if(flight.satellite.active){auto q=localPoint(flight.satellite.p,flight.planet.radius);DrawSphereEx(q,.08f,6,8,SKYBLUE);mark(q,"Satellite");}if(paths){auto line=[&](const auto& v,Color color){for(size_t i=1;i<v.size();++i)DrawLine3D(localPoint(v[i-1],flight.planet.radius),localPoint(v[i],flight.planet.radius),color);};line(nav.trail,SKYBLUE);line(nav.predicted,nav.impact?RED:LIME);}}
  }
  if((level==0||moonOverview)&&(transfer.active||(transfer.arrived&&paths))){
   Vector3 previous=point(mapPathPoint(transfer,execution,days,0.,moonOverview));for(int i=1;i<=96;++i){double p=i/96.;auto q=point(mapPathPoint(transfer,execution,days,p,moonOverview));DrawLine3D(previous,q,p<=transfer.progress()?SKYBLUE:LIME);previous=q;}
  }
  DrawSphereEx(craft,level==0?.13f:.12f,6,8,WHITE);mark(craft,"Spacecraft");EndMode3D();
  int w=GetScreenWidth(),h=GetScreenHeight();auto onScreen=[&](Vector3 p,Vector2 q){float dx=p.x-c.position.x,dy=p.y-c.position.y,dz=p.z-c.position.z;return dx*(c.target.x-c.position.x)+dy*(c.target.y-c.position.y)+dz*(c.target.z-c.position.z)>0&&q.x>=0&&q.x<w&&q.y>=0&&q.y<h;};
  auto shipScreen=GetWorldToScreen(craft,c);if(onScreen(craft,shipScreen)){DrawCircleLines(int(shipScreen.x),int(shipScreen.y),7,SKYBLUE);DrawCircleLines(int(shipScreen.x),int(shipScreen.y),3,WHITE);}
  std::array<Rectangle,bodyCount+3> used{};int n=0;if(labels)for(int i=0;i<count;++i){auto p=points[i];auto q=GetWorldToScreen(p,c);if(!onScreen(p,q))continue;int tw=MeasureText(names[i],14)+8;for(int k=0;k<6;++k){Rectangle r{q.x+8,q.y-16+18*k,float(tw),17};if(r.x+r.width>w||r.y<65||r.y+r.height>h-28)continue;bool ok=true;for(int j=0;j<n;++j)if(CheckCollisionRecs(r,used[j]))ok=false;if(!ok)continue;used[n++]=r;DrawLineV(q,{r.x,r.y+8},GRAY);DrawRectangleRec(r,Fade(BLACK,.75f));DrawText(names[i],int(r.x)+4,int(r.y)+1,14,WHITE);break;}}
  DrawText(level==0?TextFormat("UNIVERSAL VIEW | %s - schematic distances",stellarName):moonOverview?"ZEVOTU / LUMERA | Separate lunar navigation":"UNIVERSAL VIEW | Local physical scale",12,12,18,WHITE);
  DrawText(TextFormat("Target: %s | Paths %s | %s",target==7?"Lumera":bodies[target].name,paths?"ON":"OFF",followCraft?"Following craft":"Free camera"),12,35,14,LIGHTGRAY);
  if(level==1&&body==2&&paths)DrawText("Green markers: 24 artificial navigation satellites | Zoom out to view",12,55,13,LIME);
  if(transfer.active)DrawText(TextFormat("%s to %s | %.1f%% | Blue: travelled / Green: remaining",execution.homeward?"Returning":"Flying",execution.homeward?"Zevotu":transfer.destination==7?"Lumera":bodies[transfer.destination].name,100*transfer.progress()),12,55,14,SKYBLUE);
  DrawText(eleeveon::mobile::hint("Tab close | F2 scale | F3 follow | Arrows / MMB pan | RMB rotate | Wheel zoom | O paths | I names | Home reset","Back | Drag to pan | Twist to rotate | Pinch to zoom"),12,h-22,12,LIGHTGRAY);
 }
};
}
