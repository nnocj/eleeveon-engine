#pragma once
#include "eleeveon/graphics/Draw.hpp"
#include "eleeveon/config/Configuration.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>
namespace eleeveon::worlds::native {
// Modular local geometry: dimensions in metres; positions relative to building floor origin.
struct InteriorPart {math::Vec3 position,size;graphics::Color color;bool solid;};
struct InteriorDoor {double x,z,width,height;bool alongX,open=false;};
struct InteriorSeat {double x,z,standX,standZ,yaw;};
class SchoolInterior {
 using Color=graphics::Color;
 std::vector<InteriorPart> parts_;std::vector<InteriorDoor> doors_;std::vector<InteriorSeat> seats_;
 void part(double x,double y,double z,double w,double h,double d,Color c,bool solid=false){parts_.push_back({{x,y,z},{w,h,d},c,solid});}
 void wall(double x,double z,double w,double d){part(x,1.6,z,w,3.2,d,wallColor,true);}
 void window(double x,double z,double w){ // actual wall opening, framed glazed insert
  part(x,.5,z,w,1,.18,wallColor,true);part(x,2.8,z,w,.8,.18,wallColor,true);
  part(x,1.7,z,w,1.4,.08,{107,169,193,255},true);
  for(double side:{-1.,1.}){part(x+side*(w/2-.045),1.7,z,.09,1.4,.14,frameColor);part(x,1.7+side*.655,z,w,.09,.14,frameColor);}
  part(x,1.7,z,.075,1.4,.13,frameColor);part(x,1.7,z,w,.075,.13,frameColor);part(x,.98,z,w+.12,.09,.34,frameColor);
 }
 void desk(double x,double z){part(x,.77,z,1.2,.08,.55,wood,true);for(double dx:{-.49,.49})for(double dz:{-.19,.19})part(x+dx,.36,z+dz,.065,.72,.065,metal,true);}
 void chair(double x,double z,double aisle){part(x,.45,z,.48,.08,.48,wood,true);part(x,.72,z+.22,.48,.48,.07,wood,true);for(double dx:{-.18,.18})for(double dz:{-.18,.18})part(x+dx,.21,z+dz,.055,.42,.055,metal,true);seats_.push_back({x,z,aisle,z,3.141592653589793});}
public:
 double x=1305,z=1300,base=0;std::string name="Old City School";Color wallColor{225,213,182,255},frameColor{75,104,112,255},wood{151,100,55,255},metal{66,77,83,255};
 bool enabled=false;int seated=-1;
 const auto& parts()const{return parts_;}const auto& doors()const{return doors_;}const auto& seats()const{return seats_;}
 void load(const std::filesystem::path& atlas){using namespace config;auto doc=config::load(atlas,"school",{{"name",{Type::Text,true}},{"x-m",{Type::Real,true}},{"z-m",{Type::Real,true}},{"wall-red",{Type::Integer,true}},{"wall-green",{Type::Integer,true}},{"wall-blue",{Type::Integer,true}}});name=doc.get<std::string>("name");x=doc.get<double>("x-m");z=doc.get<double>("z-m");auto channel=[&](const char* k){auto v=doc.get<long long>(k);if(v<0||v>255)throw std::runtime_error("school colour range");return static_cast<unsigned char>(v);};wallColor={channel("wall-red"),channel("wall-green"),channel("wall-blue"),255};if(!std::isfinite(x)||!std::isfinite(z)||name.empty())throw std::runtime_error("invalid school location");build();}
 void build(){parts_.clear();doors_.clear();seats_.clear();seated=-1;
  part(0,-.06,0,12,.12,10,{181,177,158,255});part(0,3.28,0,12.3,.16,10.3,{120,77,57,255});
  // Front entry: opening 1.8 m wide. Side walls, rear windows and hall partitions.
  wall(-3.45,5,5.1,.18);wall(3.45,5,5.1,.18);part(0,2.8,5,1.8,.8,.18,wallColor,true);doors_.push_back({0,5,1.8,2.4,true});
  wall(-6,0,.18,10);wall(6,0,.18,10);
  wall(-5.25,-5,1.5,.18);window(-3.5,-5,2);wall(0,-5,5,.18);window(3.5,-5,2);wall(5.25,-5,1.5,.18);
  for(double side:{-1.,1.}){double xx=side*1.2;wall(xx,-1.9,.16,6.2);wall(xx,3.9,.16,2.2);part(xx,2.8,2,.16,.8,1.6,wallColor,true);doors_.push_back({xx,2,1.6,2.4,false});
   for(double zz:{-.4,-2.2}){desk(side*3.9,zz-.64);chair(side*3.9,zz,side*2.65);}
   part(side*3.6,1.75,-4.86,2.5,1.05,.06,{37,68,53,255});part(side*3.6,.82,-3.95,1.45,.09,.5,wood,true);part(side*3.6,.39,-3.95,1.3,.78,.4,wood,true);
  }
  for(double xx:{-3.6,0.,3.6})for(double zz:{-2.7,2.8})part(xx,3.12,zz,1.3,.06,.22,{255,242,191,255});
 }
 bool near(double xx,double zz,double pad=0)const{return enabled&&std::abs(xx-x)<=6+pad&&std::abs(zz-z)<=5+pad;}
 bool inside(double xx,double zz)const{return near(xx,zz,-.12);}
 // Open doors slide into a wall-side pocket. Collision and rendered geometry use the same pose.
 struct DoorPose{double x,z,w,d;};
 DoorPose pose(const InteriorDoor& a)const {if(a.open)return {a.x+(a.alongX?-a.width:0),a.z+(!a.alongX?-a.width:0),a.alongX?a.width:.10,a.alongX?.10:a.width};return {a.x,a.z,a.alongX?a.width:.10,a.alongX?.10:a.width};}
 bool collision(double xx,double zz,double radius)const{if(!near(xx,zz,radius+1))return false;xx-=x;zz-=z;auto hit=[&](double a,double b,double w,double d){return std::abs(xx-a)<w/2+radius&&std::abs(zz-b)<d/2+radius;};for(auto& p:parts_)if(p.solid&&p.position.y-p.size.y/2<1.8&&hit(p.position.x,p.position.z,p.size.x,p.size.z))return true;for(auto& a:doors_){auto p=pose(a);if(hit(p.x,p.z,p.w,p.d))return true;}return false;}
 bool interact(float& xx,float& zz,float& yaw,std::string& status){if(!near(xx,zz,2.5))return false;if(seated>=0){auto s=seats_[seated];if(collision(x+s.standX,z+s.standZ,.35)){status="Seat exit blocked";return true;}xx=float(x+s.standX);zz=float(z+s.standZ);seated=-1;status="Standing - E to sit or open door";return true;}
  double best=1.6;int door=-1,seat=-1;for(int i=0;i<int(doors_.size());++i){auto a=doors_[i];double dist=std::hypot(xx-x-a.x,zz-z-a.z);if(dist<best){best=dist;door=i;}}
  for(int i=0;i<int(seats_.size());++i){auto s=seats_[i];double dist=std::hypot(xx-x-s.standX,zz-z-s.standZ);if(inside(xx,zz)&&dist<best){best=dist;seat=i;door=-1;}}
  if(door>=0){auto& a=doors_[door];if(a.open){auto closed=a;closed.open=false;auto p=pose(closed);if(std::abs(xx-x-p.x)<p.w/2+.42&&std::abs(zz-z-p.z)<p.d/2+.42){status="Step away before closing door";return true;}}a.open=!a.open;status=a.open?"Door open - walk through":"Door closed";return true;}
  if(seat>=0){auto s=seats_[seat];xx=float(x+s.x);zz=float(z+s.z);yaw=float(s.yaw);seated=seat;status="Seated in classroom - E to stand";return true;}
  status=inside(xx,zz)?"School: walk to a door or chair; E to interact":"School entrance: move closer and press E";return true;
 }
 void draw(graphics::DrawList& l,double px,double py,double pz,const graphics::Matrix& vp)const{if(!enabled||std::hypot(px-x,pz-z)>240)return;math::Vec3 origin{x-px,base-py,z-pz};for(auto& a:parts_)l.box(origin+a.position,a.size,a.color,vp);for(auto& a:doors_){auto p=pose(a);l.box(origin+math::Vec3{p.x,a.height/2,p.z},{p.w,a.height,p.d},wood,vp);l.box(origin+math::Vec3{p.x+(a.alongX?.45:0),1.05,p.z+(a.alongX?0:.45)},{.1,.1,.12},metal,vp);}}
};
}
