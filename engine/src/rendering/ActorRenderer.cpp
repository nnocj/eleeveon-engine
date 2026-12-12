#include "eleeveon/engine/MobilePresentation.hpp"
#include "SceneRenderInternal.hpp"
#include <algorithm>
#include <cmath>
#include "rlgl.h"
#include "eleeveon/engine/VehicleGeometry.hpp"
#include "eleeveon/engine/CharacterGeometry.hpp"
namespace labadi {
void renderVehicle(const eleeveon::engine::VehicleDesign& v,Vector3 p,float heading,Color paint,const eleeveon::engine::VehiclePhysics& motion,bool lights,float door,bool occupied){
 using namespace eleeveon::engine;
 const bool economy=eleeveon::mobile::active||renderQuality().actorRange<100;
 rlPushMatrix();rlTranslatef(p.x,p.y,p.z);rlRotatef(heading*57.2957795f,0,1,0);
 rlPushMatrix();rlTranslatef(0,.4f+motion.suspensionHeight,0);rlRotatef(vehicleVisualRoll(motion.bodyRoll,v.wheels.size()==2)*57.29578f,0,0,1);rlRotatef(motion.bodyPitch*57.29578f,1,0,0);rlTranslatef(0,-.4f,0);
 for(auto b:v.boxes){if((eleeveon::mobile::active||(economy&&!occupied))&&!mobileVehiclePartVisible(b.part,v.wheels.size()==2,door))continue;if(b.part==VehiclePart::Glass||b.part==VehiclePart::DoorGlass||b.part==VehiclePart::Door)continue;Color c=paint;switch(b.part){case VehiclePart::Glass:c={75,112,135,255};break;case VehiclePart::Headlight:c=lights?RAYWHITE:Color{145,150,155,255};break;case VehiclePart::TailLight:c=motion.brakeLamp>.05f?Color{255,35,20,255}:lights?Color{180,20,15,255}:Color{80,12,10,255};break;case VehiclePart::Indicator:c=motion.signalOn()&&(motion.indicator==2||motion.indicator*(b.x>0?1:-1)>0)?ORANGE:Color{95,65,20,255};break;case VehiclePart::ReverseLight:c=motion.reverseLamp?RAYWHITE:Color{110,110,110,255};break;case VehiclePart::Bumper:case VehiclePart::Seat:c=DARKGRAY;break;case VehiclePart::Dashboard:case VehiclePart::Interior:case VehiclePart::Trim:c={35,39,43,255};break;case VehiclePart::Mirror:c={130,155,170,255};break;case VehiclePart::Metal:c={170,175,180,255};break;case VehiclePart::Cargo:c=LIGHTGRAY;break;default:break;}DrawCube({b.x,b.y,b.z},b.w,b.h,b.d,c);}
 if(occupied&&!eleeveon::mobile::active){
  bool bike=v.wheels.size()==2;float x=bike?0:-v.width*.22f;float y=bike?1.15f:v.height*.72f;float z=bike?-.15f:v.length*.13f;
  DrawCube({x,y,z},.30f,.38f,.22f,BLUE);DrawSphere({x,y+.28f,z},.12f,Color{123,76,48,255});
  for(float side:{-1.f,1.f})DrawCylinderEx({x+side*.15f,y+.1f,z},{x+side*.15f,y-.05f,z+.30f},.045f,.04f,6,BLUE);
 }
 for(auto b:v.boxes){if(b.part==VehiclePart::Door){rlPushMatrix();rlTranslatef(b.x,b.y,b.z+b.d/2);rlRotatef(std::clamp(door,0.f,1.f)*65,0,1,0);DrawCube({0,0,-b.d/2},b.w,b.h,b.d,paint);rlPopMatrix();}}
 for(auto b:v.boxes){b=mobileVehicleGlazing(b);if(b.part==VehiclePart::DoorGlass){rlPushMatrix();rlTranslatef(b.x,b.y,b.z+b.d/2);rlRotatef(std::clamp(door,0.f,1.f)*65,0,1,0);DrawCube({0,0,-b.d/2},b.w,b.h,b.d,(economy?Color{58,87,109,255}:Color{100,155,185,75}));rlPopMatrix();}else if(b.part==VehiclePart::Glass)DrawCube({b.x,b.y,b.z},b.w,b.h,b.d,(economy?Color{58,87,109,255}:Color{100,155,185,75}));}

 rlPopMatrix();
 size_t wheelIndex=0;for(auto w:v.wheels){
  rlPushMatrix();rlTranslatef(w.x,w.y+motion.wheelOffset[wheelIndex++],w.z);if(w.steering)rlRotatef(motion.steeringAngle*57.29578f,0,1,0);rlRotatef(motion.wheelTravel/w.radius*57.29578f,1,0,0);
  DrawCylinderEx({-w.width/2,0,0},{w.width/2,0,0},w.radius,w.radius,economy?12:16,BLACK);
  DrawCylinderEx({-w.width*.51f,0,0},{w.width*.51f,0,0},w.radius*.52f,w.radius*.52f,economy?8:12,GRAY);
  if(!economy)for(float side:{-1.f,1.f})for(int j=0;j<3;++j){float a=j*1.04719755f;float y=std::cos(a)*w.radius*.46f,z=std::sin(a)*w.radius*.46f;DrawCylinderEx({side*w.width*.53f,-y,-z},{side*w.width*.53f,y,z},w.radius*.035f,w.radius*.035f,4,LIGHTGRAY);}
  rlPopMatrix();
 }
 rlPopMatrix();
}
void person(Vector2 p,Color c,float base,unsigned id,float motion,float heading,float run,float crouch,float air,float landing,bool riding,float seated){
 using namespace eleeveon::engine;const bool economy=eleeveon::mobile::active||renderQuality().actorRange<100;auto sphere=[&](Vector3 p,float r,Color c){if(economy)DrawSphereEx(p,r,5,6,c);else DrawSphere(p,r,c);};auto d=humanDesign(id);auto pose=humanPose(d,float(GetTime())*(7+4*run)+float(id%31)*.71f,motion,run,crouch,air,landing);if(seated>=0)pose=blendHumanPose(pose,ridingPose(d,riding),seated);else if(riding)pose=ridingPose(d,true);const Color skins[]={{91,54,35,255},{123,76,48,255},{157,101,67,255},{187,132,94,255},{215,169,130,255}};Color skin=skins[d.skin];
 // Preserve the existing player camera scale: human proportions are scaled to the legacy avatar height.
 float scale=(seated>=0?4.2f+(1.75f-4.2f)*seated:(riding?1.75f:4.2f))/d.height;auto at=[&](HumanPoint v){return Vector3{p.x*S+scale*(v.x*std::cos(heading)+v.z*std::sin(heading)),base+v.y*scale,p.y*S+scale*(-v.x*std::sin(heading)+v.z*std::cos(heading))};};
 auto limb=[&](HumanPoint a,HumanPoint b,float r,Color col){DrawCylinderEx(at(a),at(b),r*scale,r*.85f*scale,economy?5:8,col);};
 auto chest=pose.neck;chest.y-=d.height*.10f;auto waist=pose.pelvis;waist.y+=d.height*.08f;limb(waist,chest,d.shoulder*.37f,c);limb(pose.pelvis,waist,d.hip*.46f,DARKGRAY);limb(chest,pose.neck,d.shoulder*.30f,c);limb(pose.neck,pose.head,.045f,skin);sphere(at(pose.head),d.height*.065f*scale,skin);auto hair=pose.head;hair.y+=d.height*.045f;sphere(at(hair),d.height*(.045f+.005f*d.hair)*scale,DARKBROWN);
 for(int i=0;i<2;++i){float sign=i?1.f:-1.f;auto ear=pose.head;ear.x+=sign*d.height*.061f;sphere(at(ear),d.height*.014f*scale,skin);auto eye=pose.head;eye.x+=sign*d.height*.023f;eye.z+=d.height*.057f;eye.y+=d.height*.012f;sphere(at(eye),d.height*.009f*scale,BLACK);}auto nose=pose.head;nose.z+=d.height*.063f;sphere(at(nose),d.height*.014f*scale,skin);
 for(int i=0;i<2;++i){sphere(at(pose.shoulder[i]),.067f*scale,c);limb(pose.shoulder[i],pose.elbow[i],.065f,c);limb(pose.elbow[i],pose.hand[i],.045f,skin);sphere(at(pose.hand[i]),.045f*scale,skin);limb(pose.hip[i],pose.knee[i],.085f,DARKGRAY);limb(pose.knee[i],pose.foot[i],.06f,DARKGRAY);auto toe=pose.foot[i];toe.z+=.10f;limb(pose.foot[i],toe,.055f,BLACK);auto sole=pose.foot[i];sole.y-=.025f;auto soleToe=toe;soleToe.y-=.025f;limb(sole,soleToe,.047f,DARKGRAY);}
}

}
