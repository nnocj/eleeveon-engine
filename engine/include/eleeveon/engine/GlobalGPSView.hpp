#pragma once
#include "GlobalNavigation.hpp"
#include "CivilRunwayTrack.hpp"
#include "PlanetaryGeography.hpp"
#include "NavigationSatellites.hpp"
#include "raylib.h"
#include "eleeveon/engine/CampusNavigation.hpp"
#include "labadi/RoadNetwork.hpp"
#include "eleeveon/engine/MapViewport.hpp"
#include <limits>
namespace eleeveon::engine::planet::chart {
struct GPSView {
 Chart chart;bool active=false,searching=false;Waypoint target;Catalogue catalogue;std::string query;int selection=0;
 std::vector<Destination> results()const{Geo g;if(parseCoordinates(query,g))return {{"Coordinates","Geographic waypoint",g,false}};return catalogue.search(query);}
 void persist()const{target.save("zevotu-gps-v1.cfg");}
 void restore(){target.load("zevotu-gps-v1.cfg");}
 void beginSearch(){searching=true;query.clear();selection=0;}
 Rectangle lastBounds{};
 struct LocalFootprint {Geo center;std::array<Geo,4> corners;int campus=0;};
 struct LocalRoad {Geo a,b;double width;};
 std::vector<LocalFootprint> footprints;std::vector<LocalRoad> localRoads;
 template<class Atlas> void loadLocalDetail(const Atlas& atlas){footprints.clear();localRoads.clear();for(const auto& b:atlas.buildings()){LocalFootprint f;f.center=fromAtlas(b.position.x,b.position.y);f.campus=campus::group(b.id);int i=0;for(auto pair:std::array<std::pair<float,float>,4>{{{-1,-1},{1,-1},{1,1},{-1,1}}})f.corners[i++]=fromAtlas(b.position.x+pair.first*b.width*.5,b.position.y+pair.second*b.depth*.5);footprints.push_back(f);}for(const auto& road:atlas.roads()){if(road.kind=="rail_tunnel"||road.kind=="road_tunnel")continue;for(size_t i=1;i<road.path.size();++i)localRoads.push_back({fromAtlas(road.path[i-1].x,road.path[i-1].y),fromAtlas(road.path[i].x,road.path[i].y),region::atlasToMetres(labadi::roads::widthFor(road.kind))});}}
 Rectangle searchButton(Rectangle r)const{return {r.x+8,r.y+8,std::min(310.f,r.width-16),28};}
 Rectangle searchPanel(Rectangle r)const{return {r.x+8,r.y+8,std::min(530.f,r.width-16),0};}
 void choose(const Destination& d){target.set(d.location,d.name);persist();chart.center=d.location;chart.span=d.kind=="Continent"?500000.:(d.kind=="campus"||d.kind=="facility"||d.kind=="Campus entrance"||d.kind=="Geographic waypoint")?150.:(d.kind=="Underwater discovery"||d.kind=="Underwater cavern entrance")?750.:3500.;dirty=true;searching=false;}
 void searchInput(){bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
#if !defined(__ANDROID__)
  if(ctrl&&IsKeyPressed(KEY_V)){const char* clip=GetClipboardText();if(clip){query.clear();for(;*clip&&query.size()<96;++clip){unsigned char c=*clip;if(c=='\r'||c=='\n'||c=='\t')c=' ';if(c>=32&&c<=126)query+=char(c);}selection=0;}}
#endif
  if(ctrl&&IsKeyPressed(KEY_A)){query.clear();selection=0;}int k=GetCharPressed();while(k){if(!ctrl&&k>=32&&k<=126&&query.size()<96){query+=char(k);selection=0;}k=GetCharPressed();}if(IsKeyPressed(KEY_BACKSPACE)&&!query.empty()){query.pop_back();selection=0;}if(IsKeyPressed(KEY_ESCAPE)){searching=false;return;}auto list=results();if(list.empty())return;if(IsKeyPressed(KEY_UP))selection=(selection+int(list.size())-1)%int(list.size());if(IsKeyPressed(KEY_DOWN))selection=(selection+1)%int(list.size());if(IsKeyPressed(KEY_ENTER)){choose(list[std::clamp(selection,0,int(list.size())-1)]);return;}if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){auto r=searchPanel(lastBounds);auto m=GetMousePosition();for(size_t i=0;i<list.size();++i)if(CheckCollisionPointRec(m,{r.x+4,r.y+83+float(i)*28,r.width-8,27})){choose(list[i]);return;}}}
 void drawSearch(Rectangle r)const{if(!searching){auto b=searchButton(r);DrawRectangleRec(b,{10,22,34,240});DrawRectangleLinesEx(b,1,SKYBLUE);DrawText("Search name / coordinates  [F]",int(b.x+8),int(b.y+6),15,RAYWHITE);return;}auto list=results();auto panel=searchPanel(r);float w=panel.width,x=panel.x,y=panel.y;DrawRectangleRec({x,y,w,87.f+28.f*float(list.size())},{10,22,34,250});DrawText("DESTINATION SEARCH",int(x+8),int(y+7),15,SKYBLUE);Rectangle field{x+8,y+28,w-16,25};DrawRectangleRec(field,{33,50,65,255});DrawRectangleLinesEx(field,1,SKYBLUE);BeginScissorMode(int(field.x+2),int(field.y),int(field.width-4),int(field.height));DrawText(query.empty()?"Type a name or latitude, longitude":query.c_str(),int(field.x+5),int(field.y+5),15,query.empty()?LIGHTGRAY:RAYWHITE);EndScissorMode();DrawText("Ctrl+V paste | Ctrl+A clear | Enter / click result",int(x+8),int(y+60),12,LIGHTGRAY);for(size_t i=0;i<list.size();++i){int yy=int(y+83+28*i);if(int(i)==selection)DrawRectangle(int(x+4),yy,int(w-8),27,{50,81,99,255});DrawText(list[i].name.c_str(),int(x+8),yy+5,14,RAYWHITE);}if(list.empty())DrawText("No matching destination",int(x+8),int(y+78),13,ORANGE);}

 static constexpr int columns=100,rows=60;
 std::array<Color,columns*rows> colours{};bool dirty=true;float aspect=0;
 void open(Geo g){active=true;chart.center=g;chart.span=chart.maximum();chart.rotation=0;dirty=true;}
 void close(){active=false;searching=false;}
 float half(Rectangle r)const{return std::max(1.f,std::min(r.width,r.height)*.5f);}
 Vector2 screen(Rectangle r,Point p)const{return {r.x+r.width*.5f+float(p.x)*half(r),r.y+r.height*.5f+float(p.y)*half(r)};}
 MapTwist mobileTwist;
 void input(Rectangle r,Geo player){if(searching){searchInput();return;}if(IsKeyPressed(KEY_F)){beginSearch();return;}auto m=GetMousePosition();if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(m,searchButton(r))){beginSearch();return;}if(IsKeyPressed(KEY_HOME)){chart.center=player;dirty=true;}if(IsKeyPressed(KEY_BACKSPACE)){target.clear();persist();}
#if defined(__ANDROID__)
  if(GetTouchPointCount()==2){auto a=GetTouchPosition(0),b=GetTouchPosition(1);if(CheckCollisionPointRec(a,r)&&CheckCollisionPointRec(b,r)){chart.rotate(mobileTwist.step(GetTouchPointId(0),GetTouchPointId(1),{a.x,a.y},{b.x,b.y})*deg);chart.zoom(std::log(mobileTwist.zoomRatio)/std::log(1.35));dirty=true;return;}}mobileTwist.clear();
#endif
  if(CheckCollisionPointRec(m,r)){double wheel=GetMouseWheelMove();if(wheel!=0){if(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))chart.rotate(wheel*10*deg);else chart.zoom(wheel);dirty=true;}if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){auto d=GetMouseDelta();if(d.x){chart.rotate(d.x*.55*deg);dirty=true;}}if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){auto d=GetMouseDelta();if(d.x||d.y)dirty=chart.pan(-d.x/half(r),-d.y/half(r))||dirty;}if(IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)){Geo q;if(chart.inverse((m.x-r.x-r.width*.5)/half(r),(m.y-r.y-r.height*.5)/half(r),q)){target.set(q);persist();}}}
  if(IsKeyPressed(KEY_R)){chart.rotation=0;dirty=true;}if(IsKeyPressed(KEY_EQUAL)){chart.zoom(1);dirty=true;}if(IsKeyPressed(KEY_MINUS)){chart.zoom(-1);dirty=true;}
 }
 void guidance(Geo player,bool underground,int y,const CivilRunwayTrack::Path& route={})const{if(!target.marked||underground)return;auto label=route.complete?"GPS: RUNWAY REACHED":route.valid?TextFormat("GPS: %s | %.2f km | %.0f deg true",route.leg(),route.legDistance/1000,bearing(player,route.next)):(global::distance(player,target.location)<1000.?TextFormat("GPS: %.1f m direct | %.0f deg true",global::distance(player,target.location),bearing(player,target.location)):TextFormat("GPS: %.2f km direct | %.0f deg true",global::distance(player,target.location)/1000,bearing(player,target.location)));int w=MeasureText(label,14)+16;int x=std::max(8,(GetScreenWidth()-w)/2);DrawRectangle(x,y,w,24,{12,24,36,225});DrawText(label,x+8,y+5,14,GOLD);}
 void draw(Rectangle r,Geo player,double epoch,bool underground,double heading=std::numeric_limits<double>::quiet_NaN(),const CivilRunwayTrack::Path& route={}){if(r.width<=0||r.height<=0)return;lastBounds=r;Planet p;float a=r.width/r.height;if(std::abs(a-aspect)>.0001){aspect=a;dirty=true;}
  const float cw=r.width/columns,ch=r.height/rows;float h=half(r);
  if(dirty){for(int j=0;j<rows;++j)for(int i=0;i<columns;++i){Geo g;Color color{12,23,35,255};if(chart.inverse(((i+.5)*cw-r.width*.5)/h,((j+.5)*ch-r.height*.5)/h,g)){auto c=geographyColour(geography(g));color={static_cast<unsigned char>(c.r),static_cast<unsigned char>(c.g),static_cast<unsigned char>(c.b),255};}colours[j*columns+i]=color;}dirty=false;}
  DrawRectangleRec(r,{12,23,35,255});BeginScissorMode(int(r.x),int(r.y),int(r.width),int(r.height));for(int j=0;j<rows;++j)for(int i=0;i<columns;++i)DrawRectangleRec({r.x+i*cw,r.y+j*ch,cw+.25f,ch+.25f},colours[j*columns+i]);
  // Local authored detail: the same atlas geometry used by the game, not
  // just the coarse planetary terrain colours. Only draw at neighbourhood scale.
  MapPoint localCentre;if(chart.span<=650.&&toAtlas(chart.center,localCentre)){
   const double extent=chart.span*(std::max(r.width,r.height)/half(r)+1.);
   for(const auto& road:localRoads){double length=global::distance(road.a,road.b);if(global::distance(chart.center,road.a)>extent+length)continue;auto a=chart.project(road.a),b=chart.project(road.b);if(a.valid&&b.valid){auto x=screen(r,a),y=screen(r,b);float width=std::max(1.f,float(road.width*half(r)/chart.span));DrawLineEx(x,y,width+2,{69,82,76,255});DrawLineEx(x,y,width,{184,189,182,255});}}
   for(const auto& f:footprints){if(global::distance(chart.center,f.center)>extent+70.)continue;Vector2 v[4];bool ok=true;for(int i=0;i<4;++i){auto q=chart.project(f.corners[i]);if(!q.valid){ok=false;break;}v[i]=screen(r,q);}if(!ok)continue;Color c=f.campus==1?Color{235,201,127,255}:f.campus==2?Color{145,212,220,255}:Color{185,164,139,255};DrawTriangle(v[0],v[3],v[2],c);DrawTriangle(v[0],v[2],v[1],c);for(int i=0;i<4;++i)DrawLineV(v[i],v[(i+1)%4],DARKGRAY);}
  }
  // Small-scale airport and settlement chart; same rectangles as terrain survey.
  if(chart.span<18000){for(const auto& site:infrastructure::sites){if(global::distance(chart.center,site.centre)>chart.span*4+4000)continue;
   auto plot=[&](infrastructure::Rect a,Color color){Vector2 v[4];int i=0;for(auto p:{infrastructure::XY{a.x-a.w/2,a.z-a.d/2},{a.x+a.w/2,a.z-a.d/2},{a.x+a.w/2,a.z+a.d/2},{a.x-a.w/2,a.z+a.d/2}}){auto q=chart.project(infrastructure::at(site,p.x,p.z));if(!q.valid)return;v[i++]=screen(r,q);}DrawTriangle(v[0],v[3],v[2],color);DrawTriangle(v[0],v[2],v[1],color);};
   for(auto a:infrastructure::surfaces(site))plot(a,a.kind==infrastructure::Kind::Runway?Color{57,60,67,255}:Color{157,160,162,255});for(auto b:infrastructure::structures())plot(b,{214,201,177,255});
  }}
  auto marker=[&](Geo g,const char* name,Color c){auto q=chart.project(g);if(!q.valid)return;auto v=screen(r,q);if(CheckCollisionPointRec(v,r)){DrawCircleV(v,4,c);DrawText(name,int(v.x)+6,int(v.y)-7,13,RAYWHITE);}};
  for(const auto& d:catalogue.entries){if(d.kind=="Campus entrance"&&chart.span>150.)continue;if(d.kind=="campus"&&chart.span<=150.)continue;bool marine=d.kind=="Harbour"||d.kind=="Ferry"||d.kind=="Island"||d.kind=="Waterfall"||d.kind=="Lake"||d.kind=="River"||d.kind=="Rapids"||d.kind=="Marine survey"||d.kind=="Submarine survey"||d.kind=="Underwater discovery"||d.kind=="Underwater cavern entrance";
   bool volcanic=d.kind=="Volcano crater geological hazard"||d.kind=="Volcano research lookout";
   bool natural=d.kind=="Forest woodland"||d.kind=="Glacier polar ice"||d.kind=="Geothermal hot spring"||d.kind=="Geothermal geyser"||d.kind.find("Mineral deposit")==0||d.kind.find("Agriculture")==0;
   if((natural&&chart.span<100000.)||(d.local&&chart.span<20000)||d.kind=="Airport"||(!d.local&&d.kind=="Town"&&chart.span<20000)||(marine&&chart.span<(d.kind=="Underwater discovery"?5000.:80000.))||(volcanic&&chart.span<100000.))marker(d.location,d.kind=="Campus entrance"?d.name.substr(d.name.find(" / ")+3).c_str():d.name.c_str(),d.kind=="Campus entrance"?GOLD:volcanic?ORANGE:natural?GREEN:marine?Color{91,208,190,255}:SKYBLUE);}
  for(auto c:continents)marker({c.latitude,c.longitude,0},c.name,c.inhabited?GOLD:LIGHTGRAY);
  if(target.marked){auto leg=[&](Geo start,Geo end){Geo previous=start;for(int i=1;i<=128;++i){auto next=global::interpolate(start,end,i/128.);auto a=chart.project(previous),b=chart.project(next);if(a.valid&&b.valid&&std::hypot(a.x-b.x,a.y-b.y)<2.)DrawLineEx(screen(r,a),screen(r,b),2,GOLD);previous=next;}};
   if(route.valid){if(!route.complete){leg(player,route.next);if(!route.final){leg(route.gate,route.touchdown);marker(route.gate,"Runway entry",GOLD);}}marker(route.touchdown,"Touchdown zone",GOLD);}
   else {leg(player,target.location);marker(target.location,target.name.c_str(),GOLD);}}
  auto pv=chart.project(player);auto hv=headingVector(chart,player,heading);if(pv.valid&&hv.valid){auto v=screen(r,pv);if(CheckCollisionPointRec(v,r)){float dx=float(hv.x),dy=float(hv.y);Vector2 tip{v.x+dx*13,v.y+dy*13},left{v.x-dx*8-dy*7,v.y-dy*8+dx*7},right{v.x-dx*8+dy*7,v.y-dy*8-dx*7};DrawTriangle(tip,right,left,LIME);DrawLineEx(tip,left,1,WHITE);DrawLineEx(left,right,1,WHITE);DrawLineEx(right,tip,1,WHITE);DrawText("You",int(v.x)+15,int(v.y)-7,13,RAYWHITE);}}else marker(player,"You",LIME);if(chart.span>=20000)marker(fromAtlas(region::sideAtlasUnits()/2,region::sideAtlasUnits()/2),"Developed region",SKYBLUE);EndScissorMode();
  DrawRectangle(int(r.x),int(r.y+r.height-51),int(r.width),51,{12,24,36,225});auto fix=underground?navigation::Fix{}:navigation::receiver(p,player,epoch);
  DrawText(fix.valid?TextFormat("GPS %d/24 | Lat %+.7f Lon %+.7f | Radius %.2f km",fix.visible,fix.geo.lat/deg,fix.geo.lon/deg,chart.span/1000):"GPS unavailable | Map browsing only",int(r.x)+8,int(r.y+r.height-44),14,fix.valid?LIME:ORANGE);
  if(route.valid){DrawText(TextFormat("%s | Route %.2f km | Runway %03.0f deg",route.leg(),route.remaining/1000.,std::fmod(std::round(route.heading/deg),360.)),int(r.x)+8,int(r.y+r.height-23),14,GOLD);}else if(target.marked){auto waypoint=target.location;DrawText(TextFormat("Waypoint %+.7f, %+.7f | Elev %.0f m | %.2f km | Bearing %.1f deg",waypoint.lat/deg,waypoint.lon/deg,waypoint.alt,global::distance(player,waypoint)/1000,bearing(player,waypoint)),int(r.x)+8,int(r.y+r.height-23),14,GOLD);}else DrawText("F: search destinations | Middle click: waypoint | Backspace: clear",int(r.x)+8,int(r.y+r.height-23),14,RAYWHITE);
  drawSearch(r);
 }
};
}
