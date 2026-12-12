#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
#include <cmath>
#include <array>
namespace eleeveon::engine {
struct VehicleSpec {
 float mass=1400, wheelbase=2.7f, driveForce=6500, brakeForce=11000, reverseForce=3500;
 float maxForward=45, maxReverse=8, rolling=0.015f, drag=0.42f, maxSteer=0.58f, grip=0.85f;
};
struct VehicleInput {float throttle=0, brake=0, steering=0; bool reverse=false;};
struct VehiclePhysics {
 VehicleSpec spec{}; float x=0,z=0,heading=0,speed=0; float wheelTravel=0, steeringAngle=0, bodyRoll=0, bodyPitch=0;
 std::array<float,4> wheelOffset{}; float suspensionHeight=0,suspensionVelocity=0;
 void updateSuspension(float dt,const std::array<float,4>& surface,int count){
  if(!std::isfinite(dt)||dt<=0||count<1||count>4)return;
  float target=0;for(int i=0;i<count;++i){if(!std::isfinite(surface[i]))return;target+=std::clamp(surface[i],-.25f,.25f)/count;}
  dt=std::min(dt,.25f);int n=std::max(1,int(std::ceil(dt/.01f)));float h=dt/n;
  for(int j=0;j<n;++j){suspensionVelocity+=(100*(target-suspensionHeight)-16*suspensionVelocity)*h;suspensionHeight+=suspensionVelocity*h;}
  for(int i=0;i<count;++i)wheelOffset[i]=std::clamp(surface[i],-.25f,.25f);
 }
 void animate(float dt,float distance,float steer,float lateral,float acceleration){
  wheelTravel=std::remainder(wheelTravel+distance,10000.f);
  float blend=1-std::exp(-8*dt); steeringAngle+=(steer-steeringAngle)*blend;
  bodyRoll+=(std::clamp(-lateral*.018f,-.16f,.16f)-bodyRoll)*blend;
  bodyPitch+=(std::clamp(acceleration*.012f,-.09f,.09f)-bodyPitch)*blend;
 }
 void step(float dt,VehicleInput input,float grade=0,float traction=1){
  if(!std::isfinite(dt)||dt<=0)return;
  traction=std::isfinite(traction)?std::clamp(traction,.15f,1.f):1.f;
  dt=std::min(dt,0.25f); int n=std::max(1,int(std::ceil(dt/0.01f))); float h=dt/n;
  float throttle=std::clamp(input.throttle,0.f,1.f),brake=std::clamp(input.brake,0.f,1.f);
  for(int i=0;i<n;++i){
   float previous=speed;
   float drive=traction*throttle*(input.reverse?-spec.reverseForce:spec.driveForce);
   float force=drive-spec.mass*float(space::zevotuGravity)*std::sin(std::atan(grade))-spec.drag*speed*std::abs(speed);
   float resistance=spec.rolling*spec.mass*float(space::zevotuGravity)+brake*spec.brakeForce*traction;
   float predicted=speed+force/spec.mass*h, decel=resistance/spec.mass*h;
   speed=std::copysign(std::max(0.f,std::abs(predicted)-decel),predicted);
   speed=std::clamp(speed,-spec.maxReverse,spec.maxForward);
   float steer=std::clamp(input.steering,-1.f,1.f)*spec.maxSteer/(1+std::abs(speed)*0.045f);
   float curvature=std::tan(steer)/spec.wheelbase;
   if(std::abs(speed)>0.1f){float limit=traction*spec.grip*float(space::zevotuGravity)/(speed*speed);curvature=std::clamp(curvature,-limit,limit);}
   animate(h,speed*h,steer,speed*speed*curvature,(speed-previous)/h);
   heading=std::remainder(heading+speed*curvature*h,6.283185307f);
   x+=std::sin(heading)*speed*h;z+=std::cos(heading)*speed*h;
  }
 }
 float brakeLamp=0; bool reverseLamp=false; int indicator=0; float signalClock=0;
 bool signalOn() const {return indicator!=0 && signalClock<.5f;}
 void updateLights(float dt,VehicleInput input){brakeLamp=std::clamp(input.brake,0.f,1.f);reverseLamp=input.reverse || speed<-.1f;if(std::isfinite(dt)&&dt>0)signalClock=std::fmod(signalClock+dt,1.f);}
 float kmh()const{return std::abs(speed)*3.6f;}
};
}
