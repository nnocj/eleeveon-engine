#pragma once
#include "RecoveryVisualState.hpp"
#include "Aerospace.hpp"
#include "raylib.h"
#include "rlgl.h"
#include "SpacecraftVisual.hpp"
#include <cmath>
namespace eleeveon::engine::space {
inline void recoveryCapsuleVisual(){
 DrawCylinder({0,0,0},.65f,1.65f,2.4f,20,{215,220,225,255});
 DrawCylinder({0,-.22f,0},1.65f,1.48f,.22f,20,{45,40,37,255});
 DrawCylinder({0,2.4f,0},.45f,.65f,.35f,16,GRAY);
 DrawCube({0,1.55f,1.03f},.65f,.38f,.15f,{36,64,85,255});
}
inline void recoveryVehicleVisual(int vehicle,double altitude,double heading=0,double pitch=0,bool gear=true,double bank=0){
 if(vehicle==1||vehicle==7){rlPushMatrix();rlRotatef(float(heading*180/planet::pi+180),0,1,0);rlRotatef(float(-90+pitch*180/planet::pi),1,0,0);rlRotatef(float(bank*180/planet::pi),0,1,0);rlTranslatef(0,-4,0);spacecraftVisual(vehicle,1);if(gear){for(float side:{-1.f,1.f}){DrawCylinderEx({side*1.8f,2.5f,-1.5f},{side*1.8f,2.5f,-2.35f},.10f,.10f,6,GRAY);DrawCylinderEx({side*1.8f-.22f,2.5f,-2.55f},{side*1.8f+.22f,2.5f,-2.55f},.37f,.37f,10,DARKGRAY);}DrawCylinderEx({0,8,-1.5f},{0,8,-2.35f},.10f,.10f,6,GRAY);DrawCylinderEx({-.18f,8,-2.55f},{.18f,8,-2.55f},.30f,.30f,10,DARKGRAY);}rlPopMatrix();}
 else if(vehicle==reusableStarship){rlPushMatrix();rlTranslatef(0,-5.f,0);spacecraftVisual(vehicle,1);rlPopMatrix();}
 else if(vehicle==3||vehicle==4){rlPushMatrix();rlTranslatef(0,2.15f,0);spacecraftVisual(vehicle,1);if(gear)for(int i=0;i<4;++i){float a=i*1.5707963f;float x=std::cos(a),z=std::sin(a);DrawCylinderEx({x*1.55f,1.f,z*1.55f},{x*3.f,-2.1f,z*3.f},.13f,.16f,6,GRAY);DrawSphereEx({x*3.f,-2.1f,z*3.f},.28f,5,6,DARKGRAY);}rlPopMatrix();}
 else recoveryCapsuleVisual();
}
inline void recoveryFlightVisual(const Flight& f){
 if(!f.runwayRecovery()){
  if(f.poweredRecovery()){
   using namespace planet;auto basis=frame(f.planet,geographic(f.planet,f.p));auto axis=f.thrustDirection();double e=dot(axis,basis.east),z=dot(axis,basis.south),u=dot(axis,basis.up);float tilt=float(std::atan2(std::hypot(e,z),u)*180/pi);
   rlPushMatrix();if(!f.landed&&!f.failed&&f.activeFlow()>0){rlRotatef(float(std::atan2(e,z)*180/pi),0,1,0);rlRotatef(tilt,1,0,0);}
   recoveryVehicleVisual(f.vehicle,f.altitude(),0,0,f.altitude()<200||f.landed);
   if(!f.landed&&!f.failed&&f.activeFlow()>0){float power=float(std::clamp(f.activeFlow()/f.stageSpec(f.stage).flow,0.,1.)),length=6*power;
    // Nozzle exit follows the actual translated upper-stage geometry, not the vehicle centre.
    const float nozzleY=f.vehicle==reusableStarship?-7.1f:.05f;
    if(f.vehicle==reusableStarship){for(int i=0;i<4;++i){float a=i*1.5707963f,x=std::cos(a)*1.65f*.48f,z=std::sin(a)*1.65f*.48f;DrawCylinder({x,nozzleY-length,z},.05f,.32f,length,8,Fade(ORANGE,.85f));DrawCylinder({x,nozzleY-length*.45f,z},.04f,.20f,length*.45f,8,Fade(RAYWHITE,.9f));}}
    else {DrawCylinder({0,nozzleY-length,0},.06f,1.05f,length,10,Fade(ORANGE,.8f));DrawCylinder({0,nozzleY-length*.45f,0},.04f,.55f,length*.45f,8,Fade(RAYWHITE,.9f));}}rlPopMatrix();
  }else recoveryVehicleVisual(f.vehicle,f.altitude());return;}
 using namespace planet;auto geo=geographic(f.planet,f.p);auto basis=frame(f.planet,geo);auto air=f.v-rotatingAirVelocity(f.planet,f.p);double e=dot(air,basis.east),s=dot(air,basis.south),u=dot(air,basis.up),hs=std::hypot(e,s);double heading=hs>1?std::atan2(e,s):f.groundHeading;double pitch=0,bank=0;if(!f.shuttleRollout&&!f.shuttleTaxi&&!f.landed){pitch=std::clamp(std::atan2(u,std::max(1.,hs))+(f.altitude()>25000?.25:.10),-.45,.6);if(f.altitude()<180&&f.gearDeployed)pitch=std::max(pitch,.06);bank=std::clamp(f.approach().headingError*.32,-.55,.55);}recoveryVehicleVisual(f.vehicle,f.altitude(),heading,pitch,f.gearDeployed||f.shuttleRollout||f.shuttleTaxi||f.landed,bank);
}
inline void recoveryEffects(RecoveryVisualState s,double time){
 if(s.glow>.01){for(int i=0;i<16;++i){float a=i*.3926991f;float t=float(std::fmod(time*1.8+i*.618,1.));float r=1.45f+t*.6f;DrawSphereEx({r*std::cos(a),-.3f+t*4,r*std::sin(a)},.15f+float(s.glow)*.4f,5,7,Fade(t<.25f?YELLOW:ORANGE,float(s.glow)*(1-t)*.7f));}}
 if(s.canopy>.001){float r=4.5f*float(s.canopy),y=3+9*float(s.canopy);for(int i=0;i<16;++i){float a=i*.3926991f,b=(i+1)*.3926991f;Vector3 edge{r*std::cos(a),y,r*std::sin(a)},next{r*std::cos(b),y,r*std::sin(b)},mid{edge.x*.72f,y+r*.55f,edge.z*.72f},mid2{next.x*.72f,y+r*.55f,next.z*.72f},top{0,y+r*.8f,0};Color c=i%2?RAYWHITE:ORANGE;DrawTriangle3D(edge,mid,next,c);DrawTriangle3D(next,mid,edge,c);DrawTriangle3D(next,mid,mid2,c);DrawTriangle3D(mid2,mid,next,c);DrawTriangle3D(mid,top,mid2,c);DrawTriangle3D(mid2,top,mid,c);DrawLine3D({0,2.65f,0},edge,LIGHTGRAY);}}
 if(s.dust>.01){for(int i=0;i<8;++i){float a=i*.785398f;float t=float(std::fmod(time+i*.137,1.));DrawSphereEx({std::cos(a)*(1+t*3),-2.5f,std::sin(a)*(1+t*3)},.3f+t*.6f,5,7,Fade(BEIGE,float(s.dust)*(1-t)*.45f));}}
}
}
