#pragma once
#include "RegionalWeatherView.hpp"
#include "IntercontinentalPresentation.hpp"
#include "AircraftVisual.hpp"
#include "raylib.h"
#include "rlgl.h"
namespace eleeveon::engine::planet::aviation_global {
struct FlightScene {
 FlightLandscape landscape; FlightPose attitude{}; int view=0; // chase, cockpit, cabin, GPS
 void reset(){landscape.clear();attitude={};view=0;}
 void observe(const Flight& old,const Flight& f,const RunwayDeparture& d,const RunwayArrival& a){attitude=pose(old,f,d,a);if(f.airborne()&&f.aero.ready){attitude.pitch=f.aero.gamma+f.aero.alpha;attitude.bank=f.aero.bank;attitude.vertical=f.aero.vertical;}if(f.state!=State::Idle&&view!=3)landscape.update(f.location);}
 static Vector3 vec(Vec p){return {float(p.x),float(p.y),float(p.z)};}
 void draw(const Flight& f,const RunwayDeparture& d,const RunwayArrival& a,double epoch=0)const{
  auto m=previewModel(f.route.type);auto model=aviation::design(m);auto local=frame(Planet{},f.location);auto p=attitude;float lift=model.gearDepth;float yaw=float(pi-f.heading); // local model nose +Z, geographic north -Z
  float sy=std::sin(yaw),cy=std::cos(yaw);auto point=[&](float x,float y,float z){return Vector3{x*cy+z*sy,y+lift,-x*sy+z*cy};};
  auto weatherNow=weather::at(f.location,(f.regionalWeather?f.weatherEpoch:epoch)+f.elapsed);Color sky=weather::sky(weatherNow);Camera3D cam{};cam.up={0,1,0};cam.projection=CAMERA_PERSPECTIVE;cam.fovy=65;
  if(view==0){cam.position=point(0,model.length*.26f+3,-model.length*1.6f-9);cam.target=point(0,0,model.length*.25f);}
  else if(view==1){cam.position=point(-model.radius*.25f,model.radius*.30f,model.length*.37f);cam.target=point(-model.radius*.25f,model.radius*.30f+float(std::tan(p.pitch)*80),model.length*.37f+80);}
  else {cam.position=point(0,0,-model.length*.27f);cam.target=point(0,0,model.length*.24f);}
  if(view!=2)weather::celestialSky(weatherNow,f.location,(f.regionalWeather?f.weatherEpoch:epoch)+f.elapsed,cam);else ClearBackground(sky);rlSetClipPlanes(.12,180000.);BeginMode3D(cam);
  if(view!=2&&landscape.ready){std::array<Vector3,viewSide*viewSide> v{};for(size_t i=0;i<v.size();++i)v[i]=vec(local.local(landscape.vertices[i].world));
   auto tri=[&](size_t i,size_t j,size_t k){auto x=v[i],y=v[j],z=v[k];double normal=(y.z-x.z)*(z.x-x.x)-(y.x-x.x)*(z.z-x.z);if(normal<0)std::swap(y,z);auto c=landscape.vertices[i].color,b=landscape.vertices[j].color,e=landscape.vertices[k].color;double dist=std::hypot((x.x+y.x+z.x)/3.,(x.z+y.z+z.z)/3.);double haze=1-std::exp(-dist/std::max(350.,weatherNow.visibility));auto channel=[&](double x,double y,double z,double s){return static_cast<unsigned char>(std::clamp((x+y+z)/3*(1-haze)+s*haze,0.,255.));};DrawTriangle3D(x,y,z,{channel(c.r,b.r,e.r,sky.r),channel(c.g,b.g,e.g,sky.g),channel(c.b,b.b,e.b,sky.b),255});};
   for(size_t j=0;j+1<viewSide;++j)for(size_t i=0;i+1<viewSide;++i){size_t k=j*viewSide+i;tri(k,k+1,k+viewSide+1);tri(k,k+viewSide+1,k+viewSide);}
   // Pavement and buildings use the same airport chart as the movement controller.
   for(int airport=0;airport<airportCount;++airport){auto ap=airports()[airport];if(global::distance(f.location,ap.location)>12000.)continue;
    auto at=[&](double x,double z,double h){auto g=RunwayArrival::local(airport,x,z);g.alt+=h;return vec(local.local(position(Planet{},g)));};
    auto patch=[&](double x,double z,double w,double l,double h,Color col){int n=std::max(1,int(std::ceil(l/80.)));for(int k=0;k<n;++k){double z0=z-l/2+l*k/n,z1=z-l/2+l*(k+1)/n;auto a=at(x-w/2,z0,h),b=at(x+w/2,z0,h),c=at(x+w/2,z1,h),e=at(x-w/2,z1,h);aviation::quad(a,b,c,e,col);}};
    if(airport==0){for(auto r:aerospaceSurfaces)patch(r.x,r.z,r.width,r.length,.22,{78,83,87,255});for(double z=aerospaceRunwayNorth+100;z<aerospaceRunwaySouth-100;z+=60)patch(aerospaceRunwayX,z,1.6,30,.28,RAYWHITE);}
    else {auto s=infrastructure::sites[airport-1];for(auto r:infrastructure::surfaces(s))patch(r.x,r.z,r.w,r.d,.22,r.kind==infrastructure::Kind::Runway?Color{55,59,63,255}:Color{95,99,102,255});for(double z=-s.runwayLength/2+100;z<s.runwayLength/2-100;z+=60)patch(infrastructure::runwayX,z,1.3,30,.28,RAYWHITE);for(auto b:infrastructure::structures()){auto q=at(b.x,b.z,b.h*.5);DrawCube(q,float(b.w),float(b.h),float(b.d),{186,188,183,255});}}
   }
  }
  rlPushMatrix();rlTranslatef(0,lift,0);rlRotatef(yaw*180.f/float(pi),0,1,0);
  float flaps=f.airborne()?float(f.aero.flap):0;if(f.state==State::Departure&&(d.phase==RunwayDeparture::Phase::Roll||(d.phase==RunwayDeparture::Phase::Climb&&f.location.alt<d.ground+300)))flaps=.65f;else if(f.state==State::ArrivalHold&&a.phase==RunwayArrival::Phase::Final)flaps=float(a.approach.flap);else if(f.state==State::ArrivalHold&&a.phase==RunwayArrival::Phase::Rollout)flaps=1.f;
  if(view==0){rlRotatef(float(-p.pitch*180/pi),1,0,0);rlRotatef(float(-p.bank*180/pi),0,0,1);aviation::exterior(m,true,p.gear,flaps,float(std::clamp(f.speed/profile(f.route.type).cruise,0.,1.)),f.elapsed,aviationLights(f.elapsed,f.fuel>0,!p.ground,p.ground,f.speed>0,false));}
  else if(view==2){aviation::cabin(m,false);if(!model.prop){for(float side:{-1.f,1.f})DrawCube({side*model.radius*.97f,0,0},.07f,model.radius*1.6f,model.length*.65f,{207,212,216,255});DrawCube({0,model.radius*.86f,0},model.radius*1.7f,.08f,model.length*.68f,{221,225,228,255});}}
  rlPopMatrix();EndMode3D();rlSetClipPlanes(.01,1000.);
  if(view==0)weather::particles(weatherNow,GetTime());if(view==1){int w=GetScreenWidth(),h=GetScreenHeight();int y=std::max(64,h-207);DrawRectangle(0,y,w,h-y,{31,42,51,255});DrawRectangle(w/2-145,y+5,290,75,{12,24,31,255});DrawText(TextFormat("HDG %03d | ALT %.0f m",int(std::fmod(f.heading*180/pi+360,360)),f.location.alt),w/2-135,y+14,18,SKYBLUE);DrawText(TextFormat("V/S %+.1f m/s | BANK %+.0f deg",p.vertical,p.bank*180/pi),w/2-135,y+43,15,RAYWHITE);DrawText(TextFormat("%s | VIS %.1f km | WIND %.1f m/s",weather::name(weatherNow.condition),weatherNow.visibility/1000,std::hypot(weatherNow.windEast,weatherNow.windNorth)),16,y+82,14,SKYBLUE);if(f.airborne()&&f.aero.ready){DrawText(TextFormat("THR %3.0f%% | LOAD %.2fg | AOA %.1f deg",f.aero.throttle*100,f.aero.load,f.aero.alpha*180/pi),16,y+12,14,RAYWHITE);DrawText(TextFormat("STALL SPEED %.0f km/h",f.aero.stallVelocity*3.6),16,y+34,14,f.aero.stall?ORANGE:SKYBLUE);if(f.aero.stall||f.aero.overspeed)DrawText(f.aero.stall?"STALL - lower nose, add power, level wings":"OVERSPEED - reduce power",16,y+56,14,ORANGE);}}
 }
};
}
