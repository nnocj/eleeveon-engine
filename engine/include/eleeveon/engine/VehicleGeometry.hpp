#pragma once
#include "VehiclePhysics.hpp"
#include <vector>
namespace eleeveon::engine {
enum class VehicleKind { Sedan, SUV, Trotro, Bus, Truck, Motorcycle };
enum class VehiclePart { Body, Cabin, Glass, Bumper, Headlight, TailLight, Cargo, Seat, Trim, Mirror, Metal, Indicator, ReverseLight, Dashboard, Interior, Door, DoorGlass };
struct VehicleBox {float x,y,z,w,h,d; VehiclePart part;};
// Thick opaque mobile glazing separates nearly coplanar faces on low-precision
// depth buffers. Keep the door hinge longitudinal position and exterior silhouette.
inline VehicleBox mobileVehicleGlazing(VehicleBox b){
 if(b.part!=VehiclePart::Glass&&b.part!=VehiclePart::DoorGlass)return b;
 if(b.w<b.d&&b.w<.10f){b.x+=std::copysign(.025f,b.x);b.w=std::max(b.w,.05f);}
 else if(b.d<.10f){b.z+=std::copysign(.025f,b.z);b.d=std::max(b.d,.05f);}
 return b;
}
inline bool mobileVehiclePartVisible(VehiclePart part,bool motorcycle,float door){
 return motorcycle||door>=.01f||(part!=VehiclePart::Seat&&part!=VehiclePart::Dashboard&&part!=VehiclePart::Interior);
}
inline float vehicleVisualRoll(float roll,bool motorcycle){return motorcycle?std::clamp(-roll*3.5f,-.55f,.55f):roll;}
struct VehicleWheel {float x,y,z,radius,width; bool steering;};
struct VehicleDesign {float width,length,height; int seats; VehicleSpec physics; std::vector<VehicleBox> boxes; std::vector<VehicleWheel> wheels;};
inline VehicleDesign vehicleDesign(VehicleKind kind){
 VehicleDesign v{}; float r=.34f, cab=.9f; bool bike=false;
 switch(kind){
 case VehicleKind::Sedan:v.width=1.8f;v.length=4.5f;v.height=1.48f;v.seats=5;break;
 case VehicleKind::SUV:v.width=2;v.length=4.8f;v.height=1.9f;v.seats=7;r=.42f;cab=1.1f;v.physics.mass=2200;v.physics.driveForce=8500;break;
 case VehicleKind::Trotro:v.width=2;v.length=5.4f;v.height=2.45f;v.seats=15;r=.4f;cab=1.65f;v.physics.mass=3000;v.physics.driveForce=8500;v.physics.maxForward=32;break;
 case VehicleKind::Bus:v.width=2.55f;v.length=11;v.height=3.2f;v.seats=45;r=.52f;cab=2.15f;v.physics.mass=11000;v.physics.driveForce=26000;v.physics.brakeForce=65000;v.physics.maxForward=28;break;
 case VehicleKind::Truck:v.width=2.5f;v.length=8;v.height=3.3f;v.seats=3;r=.52f;cab=1.9f;v.physics.mass=7500;v.physics.driveForce=22000;v.physics.brakeForce=45000;v.physics.maxForward=30;break;
 case VehicleKind::Motorcycle:v.width=.75f;v.length=2.1f;v.height=1.2f;v.seats=2;r=.32f;bike=true;v.physics.mass=190;v.physics.driveForce=1600;v.physics.brakeForce=1800;v.physics.reverseForce=0;v.physics.maxReverse=0;break;
 }
 float w=v.width,l=v.length,h=v.height;v.physics.wheelbase=l*(bike?.65f:.64f);
 auto box=[&](float x,float y,float z,float a,float b,float c,VehiclePart p){v.boxes.push_back({x,y,z,a,b,c,p});};
 if(bike){box(0,.68f,0,.38f,.38f,1.1f,VehiclePart::Body);box(0,.94f,-.25f,.32f,.12f,.65f,VehiclePart::Seat);box(0,1.1f,.55f,w,.08f,.12f,VehiclePart::Bumper);}
 else {float base=h-cab;box(0,(r+base)/2,0,w,base-r,l,VehiclePart::Body);float cl=kind==VehicleKind::Truck?l*.28f:kind==VehicleKind::Sedan?l*.53f:l*.85f;float cz=kind==VehicleKind::Truck?l*.32f:0;box(0,base+cab/2,cz,w*.91f,cab,cl,VehiclePart::Cabin);for(float side:{-1.f,1.f}){int n=kind==VehicleKind::Bus?7:kind==VehicleKind::Trotro?4:2;for(int i=0;i<n;++i)box(side*w*.46f,base+cab*.62f,cz+cl*((i+.5f)/n-.5f),.025f,cab*.46f,cl/n*.78f,VehiclePart::Glass);}box(0,base+cab*.62f,cz+cl/2,w*.8f,cab*.46f,.035f,VehiclePart::Glass);box(0,base+cab*.62f,cz-cl/2,w*.8f,cab*.46f,.035f,VehiclePart::Glass);if(kind==VehicleKind::Truck)box(0,(h+r)/2,-l*.15f,w*.96f,h-r,l*.65f,VehiclePart::Cargo);for(float side:{-1.f,1.f}){box(side*w*.32f,r+.15f,l/2,w*.22f,.15f,.06f,VehiclePart::Headlight);box(side*w*.32f,r+.15f,-l/2,w*.22f,.15f,.06f,VehiclePart::TailLight);} }
 // Lightweight exterior details, shared by all instances of a design.
 if(bike){
  box(0,.76f,.18f,.40f,.32f,.52f,VehiclePart::Body);
  box(0,.48f,-.05f,.32f,.28f,.46f,VehiclePart::Metal);
  box(0,.94f,.70f,.24f,.20f,.12f,VehiclePart::Headlight);
  box(0,.86f,-.78f,.20f,.10f,.08f,VehiclePart::TailLight);
  for(float side:{-1.f,1.f}){
   box(side*.12f,.56f,.64f,.07f,.55f,.08f,VehiclePart::Metal);
   box(side*.30f,1.15f,.54f,.18f,.06f,.07f,VehiclePart::Trim);
   box(side*.31f,1.22f,.60f,.13f,.06f,.08f,VehiclePart::Mirror);
  }
  box(.20f,.40f,-.40f,.09f,.10f,.78f,VehiclePart::Metal);
 }else{
  float base=h-cab;
  // Replace solid cabin with roof, pillars and interior; glazing remains opaque for now.
  for(auto it=v.boxes.begin();it!=v.boxes.end();++it)if(it->part==VehiclePart::Cabin){auto c=*it;v.boxes.erase(it);box(c.x,c.y+c.h*.46f,c.z,c.w,c.h*.08f,c.d,VehiclePart::Cabin);for(float side:{-1.f,1.f})for(float end:{-1.f,1.f})box(side*c.w*.46f,c.y,c.z+end*c.d*.46f,c.w*.08f,c.h,c.d*.08f,VehiclePart::Cabin);box(0,base+.18f,c.z+c.d*.34f,c.w*.88f,.22f,c.d*.20f,VehiclePart::Dashboard);int rows=kind==VehicleKind::Bus?10:kind==VehicleKind::Trotro?4:kind==VehicleKind::Truck?1:2;for(int row=0;row<rows;++row)for(float side:{-1.f,1.f}){float z=c.z+c.d*(.25f-.65f*row/std::max(1,rows-1));box(side*c.w*.24f,base+.12f,z,c.w*.34f,.20f,.36f,VehiclePart::Seat);box(side*c.w*.24f,base+.35f,z-.16f,c.w*.34f,.46f,.10f,VehiclePart::Seat);}break;}
  for(float end:{-1.f,1.f})box(0,r+.06f,end*(l*.5f-.06f),w*.98f,.16f,.14f,VehiclePart::Bumper);
  box(0,r+.23f,l*.5f+.015f,w*.40f,.15f,.04f,VehiclePart::Trim);
  box(0,r+.18f,-l*.5f-.025f,w*.26f,.10f,.04f,VehiclePart::Metal);
  float mirrorZ=kind==VehicleKind::Truck?l*.39f:l*.22f;
  for(float side:{-1.f,1.f}){
   box(side*w*.51f,base+cab*.38f,mirrorZ,.16f,.12f,.20f,VehiclePart::Mirror);
   box(side*w*.505f,r+.12f,0,.04f,.10f,l*.48f,VehiclePart::Trim);
   if(kind==VehicleKind::Sedan||kind==VehicleKind::SUV){
    for(float z:{-l*.12f,l*.12f})box(side*w*.505f,base-.08f,z,.035f,.045f,.16f,VehiclePart::Metal);
   }
  }
 }
 // Cut a real driver-side aperture into the lower shell; keep a low floor.
 if(!bike){
  for(auto &g:v.boxes)if(g.part==VehiclePart::Glass&&g.x<0&&g.w<.1f&&g.z>0){g.part=VehiclePart::DoorGlass;break;}
  VehicleBox g{};for(auto b:v.boxes)if(b.part==VehiclePart::DoorGlass)g=b;
  if(g.d>0){for(auto it=v.boxes.begin();it!=v.boxes.end();++it)if(it->part==VehiclePart::Body){auto b=*it;v.boxes.erase(it);float lo=g.z-g.d/2,hi=g.z+g.d/2;float floor=b.h*.25f;box(0,b.y-b.h/2+floor/2,0,b.w,floor,b.d,VehiclePart::Body);float upper=b.h-floor,y=b.y+floor/2;box(b.w*.25f,y,0,b.w*.5f,upper,b.d,VehiclePart::Body);box(-b.w*.25f,y,(-b.d/2+lo)/2,b.w*.5f,upper,lo+b.d/2,VehiclePart::Body);box(-b.w*.25f,y,(hi+b.d/2)/2,b.w*.5f,upper,b.d/2-hi,VehiclePart::Body);box(g.x,y,g.z,.07f,upper,g.d,VehiclePart::Door);break;}}
 }
 for(float side:{-1.f,1.f}){
  float x=side*w*(bike?.32f:.43f), y=bike?.86f:r+.16f;
  box(x,y,bike?.72f:l*.5f+.04f,.09f,.08f,.045f,VehiclePart::Indicator);
  box(x,y,bike?-.80f:-l*.5f-.04f,.09f,.08f,.045f,VehiclePart::Indicator);
  if(!bike)box(side*w*.18f,y,-l*.5f-.04f,.12f,.08f,.045f,VehiclePart::ReverseLight);
 }
 for(float z:{-v.physics.wheelbase/2,v.physics.wheelbase/2}){if(bike)v.wheels.push_back({0,r,z,r,.16f,z>0});else for(float side:{-1.f,1.f})v.wheels.push_back({side*w*.44f,r,z,r,.24f,z>0});}
 return v;
}
}
