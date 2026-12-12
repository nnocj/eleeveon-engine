#pragma once
#include "PlanetaryTerrainStream.hpp"
#include "VehicleController.hpp"
#include "SpeedometerModel.hpp"
namespace eleeveon::engine::planet::stream {
// Reuses the road vehicle design and physics in an east/south tangent chart.
// Geographic location, not the authored Averon atlas, is authoritative.
struct RegionalGroundPlay {
 DrivenVehicle vehicle{}; bool driving=false, parked=false; Geo parkedAt{};
 int camera=1; bool follow=true; double viewYaw=0, viewPitch=.25, zoom=1; float walkMotion=0;
 static Geo offset(Geo g,double east,double south){auto f=frame(Planet{},{g.lat,g.lon,0});return geographic(Planet{},normalized(f.origin+f.east*east+f.south*south)*Planet{}.radius);}
 double heading(const Survey& s)const{return driving?std::remainder(pi-vehicle.motion.heading,2*pi):s.heading;}
 static bool surface(Survey& s,Geo& q,double margin=.45){
  if(infrastructure::blocked(q,margin)||infrastructure::aircraftBlocked(q,margin))return false;
  auto h=s.cache.sample(s.planet,q);if(!h.ready||!h.solid||h.authored){s.cache.request(address(global::unit(q)).key);return false;}
  q.alt=h.altitude;return true;
 }
 bool footprint(Survey& s,Geo& q,const VehicleDesign& design,double yaw)const{
  if(!surface(s,q))return false;
  for(double x:{-design.width*.5,design.width*.5})for(double z:{-design.length*.5,design.length*.5}){
   auto corner=offset(q,x*std::cos(yaw)+z*std::sin(yaw),-x*std::sin(yaw)+z*std::cos(yaw));
   if(!surface(s,corner)||std::abs(corner.alt-q.alt)>1.25)return false;
  }return true;
 }
 template<class ExtraClear> bool spawn(Survey& s,int kind,ExtraClear extraClear){
  if(!s.active||driving||kind<0||kind>5)return false;
  auto design=vehicleDesign(static_cast<VehicleKind>(kind));double yaw=pi-s.heading;
  for(double distance:{8.,12.,18.,25.})for(double angle:{pi/2,-pi/2,0.,pi}){
   auto q=offset(s.location,std::sin(s.heading+angle)*distance,-std::cos(s.heading+angle)*distance);
   if(!footprint(s,q,design,yaw)||!extraClear(q,design)||std::abs(q.alt-s.location.alt)>2.)continue;
   vehicle={};vehicle.design=design;vehicle.motion.spec=design.physics;vehicle.motion.heading=float(yaw);vehicle.height=float(q.alt);
   s.location=q;driving=true;parked=false;camera=1;viewYaw=0;s.status="Driving";return true;
  }s.status="No clear vehicle space nearby";return false;
 }
 bool spawn(Survey& s,int kind){return spawn(s,kind,[](Geo,const VehicleDesign&){return true;});}
 bool exit(Survey& s){
  if(!driving||std::abs(vehicle.motion.speed)>.5f)return false;
  for(double side:{1.,-1.}){double yaw=vehicle.motion.heading,d=vehicle.design.width*.5+2.;auto q=offset(s.location,side*d*std::cos(yaw),-side*d*std::sin(yaw));
   if(!surface(s,q)||std::abs(q.alt-s.location.alt)>1.)continue;
   parkedAt=s.location;parked=true;driving=false;s.heading=std::remainder(pi-yaw,2*pi);s.location=q;s.status="Vehicle parked - E to reboard";return true;
  }return false;
 }
 bool reboard(Survey& s){if(driving||!parked||global::distance(s.location,parkedAt)>6)return false;s.location=parkedAt;driving=true;parked=false;return true;}
 template<class ExtraClear> bool step(Survey& s,float dt,VehicleInput in,float traction,ExtraClear extraClear){
  if(!driving)return false;dt=std::clamp(dt,0.f,.05f);if(dt<=0)return false;
  auto& m=vehicle.motion;m.x=m.z=0;Geo start=s.location;
  auto forward=offset(start,std::sin(m.heading)*4,std::cos(m.heading)*4);double grade=surface(s,forward)?std::clamp((forward.alt-start.alt)/4.,-.6,.6):0.;
  auto next=m;next.step(dt,in,float(grade),traction);next.updateLights(dt,in);
  auto q=offset(start,next.x,next.z);double distance=std::hypot(next.x,next.z);
  if(!footprint(s,q,vehicle.design,next.heading)||!extraClear(q,vehicle.design)||std::abs(q.alt-start.alt)>distance*.65+.15){m.speed=0;m.steeringAngle=next.steeringAngle;s.status="Obstacle / terrain - reverse to clear";return false;}
  m=next;m.x=m.z=0;s.location=q;vehicle.height=float(q.alt);s.heading=heading(s);s.cache.request(address(global::unit(q)).key);s.status="Driving";return true;
 }
 SpeedReading reading()const{const auto& m=vehicle.motion;return {SpeedReference::Road,m.speed,std::max(80.,double(m.spec.maxForward)*3.6),m.speed<-.05f};}
};
}
