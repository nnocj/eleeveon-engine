#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "RegionalWeatherView.hpp"
#include "RegionalGroundPlay.hpp"
#include "RegionalAirportRenderer.hpp"
#include "TerrestrialEcology.hpp"
#include "PlanetaryTerrainLOD.hpp"
#include "NavigationSatellites.hpp"
#include "ContinentalAirportServices.hpp"
#include "AircraftVisual.hpp"
#include "IntercontinentalFlightView.hpp"
#include "MarineSurveyView.hpp"
#include "raylib.h"
#include <functional>
#include "rlgl.h"
namespace labadi {
void renderVehicle(const eleeveon::engine::VehicleDesign&,Vector3,float,Color,const eleeveon::engine::VehiclePhysics&,bool,float,bool);
void person(Vector2,Color,float,unsigned,float,float,float,float,float,float,bool,float);
}
namespace eleeveon::engine::planet::stream {
// Standalone read-only survey session: entering/exiting does not change the
// real player's location, vehicles, save data or flight state.
struct SurveyView {
 double worldEpoch=0;
 ecology::Ledger resources;double ecologyElapsed=0;
 mutable weather::CoverCache groundCover;
 Survey survey;RegionalGroundPlay groundPlay;DistantCache distant;marine::SurveyView marineSurvey;aviation_global::Preview flightPreview;bool choosing=false;bool cabinPreview=false;bool arrivalOnFoot=false;bool civilArrival=false;Geo exitPoint{};
 std::array<Geo,6> remembered{};std::array<bool,6> visited{};
 void leave(){groundPlay={};marineSurvey.close();flightPreview.close();cabinPreview=false;arrivalOnFoot=false;civilArrival=false;if(survey.active){remembered[survey.region]=survey.location;visited[survey.region]=true;}survey.end();distant.clear();choosing=false;}
 bool enter(int i){if(!survey.begin(i))return false;if(visited[i]){auto q=remembered[i];survey.cache.clear();survey.cache.request(address(global::unit(q)).key);survey.cache.pump(survey.planet);auto h=survey.cache.sample(survey.planet,q);if(h.ready&&h.solid&&!h.authored){survey.location=q;survey.location.alt=h.altitude;}else{survey.end();if(!survey.begin(i))return false;}}distant.clear();distant.request(address(global::unit(survey.location)).key);return true;}
 bool active()const{return choosing||survey.active||flightPreview.active||marineSurvey.active();}
 void open(){choosing=true;}
 void input(float dt,const std::function<bool(Geo,const VehicleDesign&)>& vehicleClear={}){
  marineSurvey.worldEpoch=worldEpoch;flightPreview.worldEpoch=worldEpoch;
  if(marineSurvey.active()){marineSurvey.input(dt);return;}
  if(flightPreview.active){
   Geo q;if(!flightPreview.connectedPlanning&&IsKeyPressed(KEY_E)&&aviation_global::rampExit(flightPreview.flight,flightPreview.arrival,q)){
    auto site=infrastructure::nearby(q);if(site){survey.cache.clear();survey.cache.request(address(global::unit(q)).key);survey.cache.pump(survey.planet);auto h=survey.cache.sample(survey.planet,q);if(h.ready&&h.solid&&!h.authored){survey.location=q;survey.location.alt=h.altitude;exitPoint=survey.location;survey.active=true;survey.region=site->continent-1;survey.heading=chart::bearing(q,flightPreview.flight.location)*pi/180;survey.pitch=0;survey.status="Arrived at destination apron";flightPreview.active=false;arrivalOnFoot=true;choosing=false;distant.clear();distant.request(address(global::unit(q)).key);return;}}
   }
   flightPreview.input(dt);if(flightPreview.active&&!flightPreview.connectedPlanning&&flightPreview.flight.state==aviation_global::State::Departure&&survey.active){survey.end();distant.clear();arrivalOnFoot=false;choosing=false;}return;
  }
  if(arrivalOnFoot&&IsKeyPressed(KEY_E)&&global::distance(survey.location,exitPoint)<6){survey.end();distant.clear();arrivalOnFoot=false;flightPreview.active=true;return;}
  if(IsKeyPressed(KEY_ESCAPE)){if(cabinPreview){cabinPreview=false;return;}if(civilArrival){survey.status="Reboard your aircraft to leave this continent";return;}if(arrivalOnFoot&&flightPreview.connected){survey.status="Reboard at the apron to leave this continent";return;}leave();return;}
  if(choosing){const int keys[]={KEY_F,KEY_I,KEY_H,KEY_J,KEY_M,KEY_A};for(int i=0;i<6;++i)if(IsKeyPressed(keys[i])&&survey.beginNature(i)){choosing=false;distant.clear();distant.request(address(global::unit(survey.location)).key);return;}for(int i=0;i<2;++i)if(IsKeyPressed(i==0?KEY_V:KEY_K)&&survey.beginVolcano(i)){choosing=false;distant.clear();distant.request(address(global::unit(survey.location)).key);return;}if(IsKeyPressed(KEY_ZERO)){choosing=false;marineSurvey.open();return;}if(IsKeyPressed(KEY_NINE)){flightPreview.open();return;}for(int i=2;i<int(infrastructure::sites.size());++i){int key=i==2?KEY_N:i==3?KEY_T:KEY_P;if(IsKeyPressed(key)&&survey.beginInfrastructure(i)){choosing=false;distant.clear();distant.request(address(global::unit(survey.location)).key);return;}}for(int i=0;i<6;++i)if(IsKeyPressed(KEY_ONE+i)&&enter(i)){choosing=false;break;}for(int i=0;i<2&&choosing;++i)if(IsKeyPressed(KEY_SEVEN+i)&&survey.beginInfrastructure(i)){choosing=false;distant.clear();distant.request(address(global::unit(survey.location)).key);}return;}
  if(!survey.active)return;
  if(auto site=infrastructure::nearby(survey.location)){auto p=infrastructure::local(*site,survey.location);auto stand=infrastructure::stands[0];if(std::hypot(p.x-stand.x,p.z-stand.z)<65&&IsKeyPressed(KEY_C))cabinPreview=!cabinPreview;}
  if(cabinPreview)return;
  double elapsed=std::clamp(double(dt),0.,.1);ecologyElapsed+=elapsed;resources.advance(elapsed);
  if(auto site=nature::nearby(survey.location)){if(IsKeyDown(KEY_R)){if(site->kind==nature::Kind::Forest)resources.collect(ecology::Resource::Timber,survey.location,elapsed);else if(site->kind==nature::Kind::Mine)resources.collect(ecology::Resource::Iron,survey.location,elapsed);else if(site->kind==nature::Kind::Farm)resources.collect(ecology::Resource::Grain,survey.location,elapsed);}if(IsKeyPressed(KEY_U))resources.unload(survey.location);}
  if(civilArrival){
   auto& gp=groundPlay;
   if(IsKeyPressed(KEY_F7))gp.camera=(gp.camera+1)%3;
   if(IsKeyPressed(KEY_F6)){gp.follow=!gp.follow;gp.viewYaw=0;}
   if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){auto d=GetMouseDelta();gp.viewYaw=std::remainder(gp.viewYaw+d.x*.004,2*pi);gp.viewPitch=std::clamp(gp.viewPitch-d.y*.004,-.15,1.15);if(!gp.driving){survey.heading=std::remainder(survey.heading+d.x*.004,2*pi);gp.viewYaw=0;}}
   else if(gp.follow)gp.viewYaw*=std::exp(-5*elapsed);
   if(gp.driving){
    if(IsKeyPressed(KEY_E)){gp.exit(survey);return;}
    auto& v=gp.vehicle;if(IsKeyPressed(KEY_H))v.lights=!v.lights;
    bool back=IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN),forward=IsKeyDown(KEY_W)||IsKeyDown(KEY_UP);VehicleInput in{};
    in.reverse=back&&v.motion.speed<=.2f;in.throttle=(forward&&v.motion.speed>=-.2f)||in.reverse;in.brake=IsKeyDown(KEY_SPACE)||(back&&v.motion.speed>.2f)||(forward&&v.motion.speed<-.2f);
    in.steering=eleeveon::mobile::tiltSteer(float(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))-float(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT)),IsKeyDown(KEY_A)||IsKeyDown(KEY_D)||IsKeyDown(KEY_LEFT)||IsKeyDown(KEY_RIGHT));
    survey.update();gp.step(survey,dt,in,float(groundCover.get(survey.location,worldEpoch).traction()),[&](Geo q,const VehicleDesign& d){return !vehicleClear||vehicleClear(q,d);});
    distant.request(address(global::unit(survey.location)).key);distant.pump(survey.planet,1);return;
   }
   if(IsKeyPressed(KEY_E)&&gp.reboard(survey))return;
  }
  if(!civilArrival&&IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){auto d=GetMouseDelta();survey.heading=std::remainder(survey.heading+d.x*.004,2*pi);survey.pitch=std::clamp(survey.pitch-d.y*.004,-1.2,1.2);}
  auto before=survey.cache.tiles().size();survey.update();bool nearBuilt=survey.cache.tiles().size()>before;
  double forward=double(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))-double(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN));
  double right=double(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))-double(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT));
  double speed=(IsKeyDown(KEY_LEFT_SHIFT)?7.:3.)*weather::walkingHazardScale(weather::at(survey.location,worldEpoch),groundCover.get(survey.location,worldEpoch));double n=std::hypot(forward,right);groundPlay.walkMotion=float(std::min(1.,n));if(n>0){auto prev=survey.location;survey.step(speed*(forward*std::sin(survey.heading)+right*std::cos(survey.heading))/n,speed*(-forward*std::cos(survey.heading)+right*std::sin(survey.heading))/n,dt);if(geology::blocksEntry(prev,survey.location,worldEpoch)||nature::blocksLava(prev,survey.location,worldEpoch)){survey.location=prev;survey.cache.request(address(global::unit(prev)).key);survey.status="Hot ground - turn back";}else if(arrivalOnFoot&&aviation_global::parkedObstacle(flightPreview.flight,survey.location)){survey.location=prev;survey.status="Parked arrival aircraft obstacle";}}
  distant.request(address(global::unit(survey.location)).key);if(!nearBuilt)distant.pump(survey.planet,1);
 }
 void draw(double epoch,const std::function<void(Geo)>& parkedAircraft={})const{
  if(marineSurvey.active()){marineSurvey.draw(epoch);return;}
  if(flightPreview.active){flightPreview.draw(epoch);return;}
  if(choosing){ClearBackground({12,24,36,255});DrawText("ZEVOTU | CONTINENTAL TERRAIN SURVEY",20,24,22,RAYWHITE);DrawText("Independent survey preview - not a travel shortcut",20,58,16,SKYBLUE);int y=95;
   for(int i=0;i<6;++i){DrawText(TextFormat("%d  %s",i+1,continents[i].name),30,y,20,RAYWHITE);y+=28;}
   for(int i=0;i<2;++i){DrawText(TextFormat("%d  %s (airport preview)",i+7,infrastructure::sites[i].name),30,y,18,SKYBLUE);y+=28;}
   DrawText("9  Intercontinental flight planning / cruise preview",30,y,18,GOLD);DrawText("0  Marine research survey (submarine / boat)",30,y+28,18,SKYBLUE);DrawText("V: Mount Varo | K: Mount Kera (volcanic lookouts)",30,y+56,17,ORANGE);DrawText("F forest | I glacier | H springs | J geyser",30,y+80,16,LIME);DrawText("M iron ridge | A coastal grain farm",30,y+104,16,GOLD);DrawText("N Norlith | T Theryn | P Iskarya airport surveys",30,y+128,15,SKYBLUE);DrawText(eleeveon::mobile::hint("Select survey | Esc return","Select survey | Back"),20,GetScreenHeight()-28,15,LIGHTGRAY);return;}
  if(!survey.active)return;
  if(cabinPreview){ClearBackground({104,133,150,255});Camera3D c{};c.position={0,.45f,11};c.target={0,.15f,-9};c.up={0,1,0};c.fovy=65;c.projection=CAMERA_PERSPECTIVE;BeginMode3D(c);aviation::cabin(aviation::Model::RegionalJet,false);EndMode3D();DrawRectangle(0,0,GetScreenWidth(),55,{15,26,35,230});DrawText("REGIONAL JET | CABIN PREVIEW",16,12,22,RAYWHITE);DrawText("C or Esc: return to ramp | Visual preview, no flight",16,36,14,SKYBLUE);return;}
  auto f=frame(survey.planet,survey.location);auto geo=geography(survey.location);
  auto weatherNow=weather::at(survey.location,epoch);auto volcanic=geology::hazard(survey.location,epoch,weatherNow.windEast,weatherNow.windNorth);weatherNow.visibility=std::max(350.,weatherNow.visibility*(1-.85*volcanic.ash));Color sky=weather::sky(weatherNow);const auto& cover=groundCover.get(survey.location,epoch);auto sunlight=weather::sunlight(survey.location,epoch);
  Camera3D c{};c.position={0,1.7f,0};c.target={float(std::sin(survey.heading)*std::cos(survey.pitch)),float(1.7+std::sin(survey.pitch)),float(-std::cos(survey.heading)*std::cos(survey.pitch))};c.up={0,1,0};c.fovy=65;c.projection=CAMERA_PERSPECTIVE;
  if(civilArrival){const auto& gp=groundPlay;double yaw=gp.heading(survey)+gp.viewYaw;double distance=(gp.driving?12.:9.)*gp.zoom;
   if(gp.camera==0){c.position={0,gp.driving?float(gp.vehicle.design.height*.82):1.7f,0};c.target={float(std::sin(yaw)),c.position.y+float(std::sin(gp.viewPitch)),float(-std::cos(yaw))};}
   else if(gp.camera==2){c.position={0,24.f,.01f};c.target={0,0,0};c.up={0,0,-1};}
   else{c.position={float(-std::sin(yaw)*distance),float(3.+distance*std::max(0.,std::sin(gp.viewPitch))),float(std::cos(yaw)*distance)};c.target={0,gp.driving?1.f:1.8f,0};}
  }
  weather::celestialSky(weatherNow,survey.location,epoch,c);rlSetClipPlanes(.15,85000.);BeginMode3D(c);
  // Render distant levels first. A downward radial skirt masks cracks between
  // different resolutions without changing physical collision surfaces.
  for(const auto& tile:distant.tiles()){
   std::array<Vector3,farStride*farStride> v{},below{};
   auto mid=f.local(tile.vertices[farCells/2*farStride+farCells/2].position);if(std::hypot(mid.x,mid.z)>85000.)continue;
   double skirt=skirtDepth(survey.planet,tile.key);
   for(size_t i=0;i<v.size();++i){auto p=tile.vertices[i].position;auto q=f.local(p);auto b=f.local(p-normalized(p)*skirt);v[i]={float(q.x),float(q.y),float(q.z)};below[i]={float(b.x),float(b.y),float(b.z)};}
   auto col=[&](int ia,int ib,int ic){auto a=tile.vertices[ia].color,b=tile.vertices[ib].color,d=tile.vertices[ic].color;double distance=std::hypot((v[ia].x+v[ib].x+v[ic].x)/3.,(v[ia].z+v[ib].z+v[ic].z)/3.);double haze=1-std::exp(-distance/std::max(350.,weatherNow.visibility*.6));auto ch=[&](double x,double y,double z,double sk){return static_cast<unsigned char>(std::clamp((x+y+z)/3.*(1-haze)+sk*haze,0.,255.));};return Color{ch(a.r,b.r,d.r,sky.r),ch(a.g,b.g,d.g,sky.g),ch(a.b,b.b,d.b,sky.b),255};};
   auto tri=[&](int a,int b,int d){auto x=v[a],y=v[b],z=v[d];auto n=cross({y.x-x.x,y.y-x.y,y.z-x.z},{z.x-x.x,z.y-x.y,z.z-x.z});if(n.y<0)std::swap(y,z);DrawTriangle3D(x,y,z,col(a,b,d));};
   for(int j=0;j<farCells;++j)for(int i=0;i<farCells;++i){int a=j*farStride+i,b=a+1,d=a+farStride,e=d+1;tri(a,b,e);tri(a,e,d);}
   auto edge=[&](int a,int b){auto color=col(a,b,b);DrawTriangle3D(v[a],below[a],v[b],color);DrawTriangle3D(v[b],below[a],below[b],color);DrawTriangle3D(v[b],below[a],v[a],color);DrawTriangle3D(below[b],below[a],v[b],color);};
   for(int i=0;i<farCells;++i){edge(i,i+1);edge(farCells*farStride+i,farCells*farStride+i+1);edge(i*farStride,(i+1)*farStride);edge(i*farStride+farCells,(i+1)*farStride+farCells);}
  }
  for(const auto& tile:survey.cache.tiles()){
   std::array<Vector3,stride*stride> v{};for(size_t i=0;i<v.size();++i){auto q=f.local(tile.vertices[i].position);v[i]={float(q.x),float(q.y),float(q.z)};}
   auto tri=[&](int ia,int ib,int ic){auto a=v[ia],b=v[ib],d=v[ic];auto normal=cross({b.x-a.x,b.y-a.y,b.z-a.z},{d.x-a.x,d.y-a.y,d.z-a.z});if(normal.y<0){std::swap(b,d);normal=normal*(-1);}
    const auto& x=tile.vertices[ia].color;const auto& y=tile.vertices[ib].color;const auto& z=tile.vertices[ic].color;
    double light=(.20+.80*weatherNow.daylight)*(.78+.22*std::clamp(dot(normal,sunlight)/std::max(1e-9,norm(normal)),0.,1.));double distance=std::hypot((a.x+b.x+d.x)/3.,(a.z+b.z+d.z)/3.);double haze=1-std::exp(-distance/std::max(350.,weatherNow.visibility*.6));
    double snow=geo.land&&tile.vertices[ia].solid&&tile.vertices[ib].solid&&tile.vertices[ic].solid?cover.snowCover()*std::clamp((normal.y/std::max(1e-9,norm(normal))-.3)/.7,0.,1.):0.;auto channel=[&](double r,double s){return static_cast<unsigned char>(std::clamp((r*(1-snow)+235*snow)*light*(1-haze)+s*haze,0.,255.));};Color col{channel((x.r+y.r+z.r)/3,sky.r),channel((x.g+y.g+z.g)/3,sky.g),channel((x.b+y.b+z.b)/3,sky.b),255};DrawTriangle3D(a,b,d,col);};
   for(int j=0;j<cells;++j)for(int i=0;i<cells;++i){int a=j*stride+i,b=a+1,d=a+stride,e=d+1;tri(a,b,e);tri(a,e,d);}
  }
  // Eruption preview: bounded stylized ash plume and incandescent crater.
  // Terrain remains the same collision mesh. No fluid-lava or tectonic solver.
  if(volcanic.site&&volcanic.range<35000&&volcanic.activity.phase==geology::Phase::Erupting){
   const auto& v=*volcanic.site;auto vent=v.vent;vent.alt=geography(vent).elevation;
   auto q=f.local(position(survey.planet,vent));auto a=volcanic.activity;
   DrawSphereEx({float(q.x),float(q.y+8),float(q.z)},float(v.crater*.17),5,8,{225,76,26,255});
   for(int i=0;i<18;++i){double t=(i+.5)/18.,drift=t*t*90.;double sway=std::sin(epoch*.025+i*1.7)*90*t;
    Vector3 pos{float(q.x+weatherNow.windEast*drift+sway),float(q.y+80+t*a.plumeHeight),float(q.z-weatherNow.windNorth*drift+sway*.4)};
    DrawSphereEx(pos,float(80+220*t),5,7,{78,75,71,static_cast<unsigned char>(170-65*t)});
   }
  }
  // Deterministic regional scenery and bounded downhill lava preview.
  auto featurePoint=[&](Geo g){auto h=survey.cache.sample(survey.planet,g);if(h.ready&&h.solid)g.alt=h.altitude;auto p=f.local(position(survey.planet,g));return Vector3{float(p.x),float(p.y),float(p.z)};};
  if(auto site=nature::nearby(survey.location,850)){
   if(site->kind==nature::Kind::Forest){for(size_t i=0;i<nature::forest().size();++i){auto tree=nature::forest()[i];if(tree.height<=0||global::distance(tree.at,survey.location)>650)continue;auto q=featurePoint(tree.at);DrawCylinder(q,.35f,.55f,float(tree.height*.68),5,{95,72,51,255});float foliage=float(std::clamp(resources.trees[i]/ecology::treeCapacity(i),.65,1.));DrawCylinder({q.x,q.y+float(tree.height*.38),q.z},0,float(tree.width)*foliage,float(tree.height*.65),7,{51,105,69,255});}}
   if(site->kind==nature::Kind::Forest||site->kind==nature::Kind::Mine||site->kind==nature::Kind::Farm){auto q=featurePoint(nature::surface(site->centre));DrawCube({q.x,q.y+.6f,q.z},4,1.2f,3,{137,103,66,255});DrawCubeWires({q.x,q.y+.6f,q.z},4,1.2f,3,DARKBROWN);DrawCylinder({q.x,q.y+1.2f,q.z},.12f,.12f,2,6,GOLD);}
   if(site->kind==nature::Kind::Mine){auto work=ecology::workPoint(ecology::Resource::Iron);for(int j=0;j<16;++j){auto q=featurePoint(nature::surface(geology::offset(work,(j%4-1.5)*3,(j/4-1.5)*3)));DrawSphereEx({q.x,q.y+.35f,q.z},float(.7+1.1*nature::hash(j+817)),4,5,resources.ore>0?Color{120,76,53,255}:Color{99,99,95,255});}}
   if(site->kind==nature::Kind::Farm){auto work=ecology::workPoint(ecology::Resource::Grain);for(int j=0;j<8;++j)for(int k=0;k<6;++k){auto q=featurePoint(nature::surface(geology::offset(work,(j-3.5)*2,(k-2.5)*3)));float h=float(.15+.7*resources.grain/ecology::grainCapacity);DrawCylinder(q,.16f,.3f,h,4,{168,151,68,255});}}
   if(site->kind==nature::Kind::Glacier){for(auto ice:nature::iceRidges()){if(ice.height<=0||global::distance(ice.at,survey.location)>1200)continue;auto q=featurePoint(ice.at);DrawCube({q.x,q.y+float(ice.height*.35),q.z},float(ice.width),float(ice.height),float(ice.width*.5),{163,213,234,255});}}
   if(site->kind==nature::Kind::Spring||site->kind==nature::Kind::Geyser){auto q=featurePoint(nature::surface(site->centre));DrawCylinder({q.x,q.y-.2f,q.z},12,12,.35f,24,{81,172,181,255});for(int i=0;i<8;++i){float t=float(std::fmod(epoch*.2+i/8.,1.));DrawSphereEx({q.x+std::sin(float(i)*2.4f)*4,q.y+1+t*6,q.z+std::cos(float(i)*2.4f)*4},.6f+t,4,6,{220,227,227,static_cast<unsigned char>(100*(1-t))});}if(site->kind==nature::Kind::Geyser){float height=float(nature::geyserHeight(epoch));if(height>0)DrawCylinder({q.x,q.y,q.z},.12f,.75f,height,8,{188,230,238,210});}}
  }
  // Wildlife stays on fixed geographic paths; use a small local rendering budget.
  if(auto site=nature::nearby(survey.location,300)){int index=int(site-nature::sites.data());unsigned rendered=0;for(const auto& animal:ecology::animals()){if(animal.site!=index||rendered>=24||global::distance(animal.anchor,survey.location)>240)continue;auto at=ecology::track(animal,ecologyElapsed);if(global::distance(at,survey.location)>180)continue;auto q=featurePoint(nature::surface(at));++rendered;
    if(animal.species==ecology::Species::Bird){q.y+=float(at.alt-geography(at).elevation);float wing=float(std::sin(ecologyElapsed*9+animal.phase)*.3);DrawSphereEx(q,.18f,4,6,{80,85,92,255});DrawTriangle3D(q,{q.x-.75f,q.y+wing,q.z+.12f},{q.x-.08f,q.y,q.z+.4f},GRAY);DrawTriangle3D(q,{q.x+.08f,q.y,q.z+.4f},{q.x+.75f,q.y+wing,q.z+.12f},GRAY);}
    else {bool deer=animal.species==ecology::Species::Deer;float scale=deer?1.f:.28f;auto ahead=ecology::track(animal,ecologyElapsed+.15);auto p=f.local(position(survey.planet,ahead));float yaw=float(std::atan2(p.x-q.x,p.z-q.z)*180/pi);rlPushMatrix();rlTranslatef(q.x,q.y,q.z);rlRotatef(yaw,0,1,0);rlScalef(scale,scale,scale);Color fur=deer?Color{144,104,65,255}:Color{127,118,105,255};DrawCube({0,.85f,0},.45f,.50f,1.2f,fur);DrawSphereEx({0,1.16f,.64f},.24f,5,7,fur);for(float x:{-.16f,.16f})for(float z:{-.4f,.4f})DrawCylinder({x,.02f,z},.055f,.075f,.65f,4,fur);if(!deer)for(float x:{-.10f,.10f})DrawCylinder({x,1.3f,.65f},.055f,.095f,.5f,5,fur);rlPopMatrix();}
  }}
  if(volcanic.site&&volcanic.range<12000){size_t i=volcanic.site==&geology::volcanoes[0]?0:1;auto& path=nature::lavaPaths()[i];auto n=nature::activePoints(i,epoch);for(size_t j=1;j<n;++j){auto a=featurePoint(path.points[j-1]),b=featurePoint(path.points[j]);a.y+=.5f;b.y+=.5f;DrawCylinderEx(a,b,7,7,5,volcanic.activity.phase==geology::Phase::Erupting?Color{240,92,26,255}:Color{114,56,38,255});}}
  // The normal regional ground view and aircraft view share the airport renderer.
  if(auto site=infrastructure::nearby(survey.location,4000)){
   infrastructure::drawRegionalAirport(*site,f,epoch,weatherNow.daylight,true);
   if(!civilArrival){auto q=f.local(position(survey.planet,infrastructure::at(*site,-620,0,1.2)));if(std::hypot(q.x,q.z)<1000){rlPushMatrix();rlTranslatef(float(q.x),float(q.y),float(q.z));rlRotatef(-90,0,1,0);aviation::exterior(aviation::Model::PrivateProp,true,true,0,0,epoch,{false,false,false,false,false,true});rlPopMatrix();}}
  }
  if(arrivalOnFoot){const auto& landed=flightPreview.flight;auto model=aviation_global::previewModel(landed.route.type);auto d=aviation::design(model);auto q=f.local(position(survey.planet,landed.location));if(std::hypot(q.x,q.z)<1500.){rlPushMatrix();rlTranslatef(float(q.x),float(q.y)+d.gearDepth,float(q.z));rlRotatef(float(180-landed.heading*180/pi),0,1,0);aviation::exterior(model,std::hypot(q.x,q.z)<180,true,0,0,epoch,{false,false,false,false,false,true});rlPopMatrix();}}
  if(civilArrival){const auto& gp=groundPlay;
   if(gp.driving){if(gp.camera!=0)labadi::renderVehicle(gp.vehicle.design,{0,0,0},gp.vehicle.motion.heading,Color{50,105,173,255},gp.vehicle.motion,gp.vehicle.lights,0,true);}
   else{if(gp.camera!=0){rlPushMatrix();rlScalef(.43f,.43f,.43f);labadi::person({0,0},BLUE,0,1,gp.walkMotion,float(pi-survey.heading),0,0,0,0,false,-1);rlPopMatrix();}
    if(gp.parked){auto q=f.local(position(survey.planet,gp.parkedAt));if(std::hypot(q.x,q.z)<250)labadi::renderVehicle(gp.vehicle.design,{float(q.x),float(q.y),float(q.z)},gp.vehicle.motion.heading,Color{50,105,173,255},gp.vehicle.motion,gp.vehicle.lights,0,false);}}
  }
  if(parkedAircraft)parkedAircraft(survey.location);
  EndMode3D();rlSetClipPlanes(.15,6500.);weather::particles(weatherNow,GetTime());
  if(civilArrival)return;
  auto fix=navigation::receiver(survey.planet,survey.location,epoch);
  DrawRectangle(12,12,std::min(530,GetScreenWidth()-24),106,{12,24,36,220});
  DrawText(TextFormat(civilArrival?"%s | EXPLORATION":"%s | TERRAIN SURVEY",infrastructure::nearby(survey.location)?infrastructure::nearby(survey.location)->name:continents[survey.region].name),22,20,19,RAYWHITE);
  DrawText(TextFormat("%s | Near %u/%u | Distant %u/%u",survey.status,unsigned(survey.cache.tiles().size()),unsigned(capacity),unsigned(distant.tiles().size()),unsigned(distant.desired().size())),22,46,15,SKYBLUE);
  DrawText(TextFormat("%.0f m | %.1f C | %s | %s",survey.location.alt,weatherNow.temperature-273.15,weather::name(weatherNow.condition),weather::name(weatherNow.biome)),22,68,15,RAYWHITE);
  if(fix.valid)DrawText(TextFormat("GPS %d/24 | Lat %+.5f Lon %+.5f",fix.visible,fix.geo.lat/deg,fix.geo.lon/deg),22,90,14,LIME);else DrawText("GPS: no fix",22,90,14,ORANGE);
  if(auto site=infrastructure::nearby(survey.location)){auto local=infrastructure::local(*site,survey.location);for(size_t i=0;i<infrastructure::stands.size();++i){auto st=infrastructure::stands[i];if(std::hypot(local.x-st.x,local.z-st.z)<65){DrawRectangle(12,126,405,46,{12,24,36,220});DrawText(TextFormat("Stand %d | %s",int(i+1),infrastructure::rampLabel(infrastructure::rampPhase(epoch,int(i)),st.model==aviation::Model::CargoJet)),22,132,15,RAYWHITE);if(i==0)DrawText("C: regional jet cabin preview",22,151,14,SKYBLUE);}}}
  if(!civilArrival&&survey.active&&aviation_global::passengerDeskNearby(survey.location,aviation_global::regionalAirport(survey.location))){DrawRectangle(12,180,420,28,{12,24,36,220});DrawText("E at aircraft stand: board | Alt+F10: runway",20,186,14,GOLD);}
  if(civilArrival)DrawText("E beside parked aircraft: reboard",20,118,14,GOLD);
  if(arrivalOnFoot&&global::distance(survey.location,exitPoint)<6){DrawRectangle(12,126,420,28,{12,24,36,220});DrawText(flightPreview.connected?"E: choose onward flight / reboard":"E: reboard parked arrival aircraft (survey preview)",20,132,14,GOLD);}
  if(volcanic.site){DrawRectangle(12,126,std::min(510,GetScreenWidth()-24),48,{37,23,20,220});DrawText(TextFormat("%s | %s",volcanic.site->name,geology::name(volcanic.activity.phase)),22,132,15,ORANGE);DrawText(TextFormat("Vent %.2f km | Ash %.0f%% | Tremor %.0f%%",volcanic.range/1000,volcanic.ash*100,volcanic.activity.tremor*100),22,151,14,RAYWHITE);}
  if(auto site=nature::nearby(survey.location,100)){DrawRectangle(12,180,std::min(510,GetScreenWidth()-24),28,{12,24,36,220});DrawText(TextFormat("%s | %s",site->name,site->category),22,185,14,LIME);}
  if(auto site=nature::nearby(survey.location)){if(site->kind==nature::Kind::Forest||site->kind==nature::Kind::Mine||site->kind==nature::Kind::Farm){double stock=site->kind==nature::Kind::Forest?resources.forestStock():site->kind==nature::Kind::Mine?resources.ore:resources.grain;DrawRectangle(12,214,std::min(540,GetScreenWidth()-24),48,{12,24,36,220});DrawText(TextFormat("Local stock %.0f kg | Pack %.1f / %.0f kg",stock,resources.load(),ecology::packCapacity),22,220,14,GOLD);DrawText("Hold R at trees / work point | U at storage marker",22,239,14,RAYWHITE);}}
  DrawRectangle(0,GetScreenHeight()-57,GetScreenWidth(),25,{12,24,36,220});DrawText(TextFormat("%s | snow %.1f cm | grip %.0f%%",weather::hazard(weatherNow,cover),cover.snowDepthM()*100,cover.traction()*100),12,GetScreenHeight()-53,14,RAYWHITE);
  DrawRectangle(0,GetScreenHeight()-32,GetScreenWidth(),32,{12,24,36,220});DrawText(eleeveon::mobile::hint("WASD / arrows walk | RMB look | Shift run | Tab GPS | Esc return","Use direction controls | Drag to look | Run | Map | Back"),12,GetScreenHeight()-25,14,RAYWHITE);
 }
};
}
