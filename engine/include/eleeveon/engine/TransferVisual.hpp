#pragma once
#include "TransferVisualScale.hpp"
#include "TransferSceneGeometry.hpp"
#include "TransferCameraGeometry.hpp"
#include "PhysicalOrbitCamera.hpp"
#include "SpacecraftVisual.hpp"
#include "PlanetMaterial.hpp"
#include "OrbitalTenderVisual.hpp"
namespace eleeveon::engine::space {
// Fixed inertial star directions projected through the current camera.
inline void drawInertialStars(const Camera3D& camera){
 constexpr double golden=2.399963229728653;
 for(int i=0;i<1400;++i){
  double y=1.-2.*(i+.5)/1400.,r=std::sqrt(1.-y*y),a=i*golden;
  Vector3 d{float(r*std::cos(a)),float(y),float(r*std::sin(a))};
  Vector3 f{camera.target.x-camera.position.x,camera.target.y-camera.position.y,camera.target.z-camera.position.z};
  if(d.x*f.x+d.y*f.y+d.z*f.z<=0)continue;
  auto q=GetWorldToScreen({camera.position.x+d.x*100,camera.position.y+d.y*100,camera.position.z+d.z*100},camera);
  if(q.x>=0&&q.y>=0&&q.x<GetScreenWidth()&&q.y<GetScreenHeight())DrawPixel(int(q.x),int(q.y),Color{190,205,230,(unsigned char)(100+i%156)});
 }
}
inline void transferPlanetMesh(int body,Vector3 center,float radius,double time){
 const int rings=radius<2?12:radius<15?24:48,slices=rings*2;constexpr double p=3.141592653589793;
 rlBegin(RL_TRIANGLES);
 auto vertex=[&](int i,int j){double lat=-p/2+p*i/rings,lon=2*p*j/slices;double x=std::cos(lat)*std::cos(lon),y=std::sin(lat),z=std::cos(lat)*std::sin(lon);auto c=planetMaterial(body,lat,lon+time*.02,-.55*x+.45*y+.70*z);rlColor4ub((unsigned char)c.r,(unsigned char)c.g,(unsigned char)c.b,255);rlVertex3f(center.x+radius*x,center.y+radius*y,center.z+radius*z);};
 for(int i=0;i<rings;++i)for(int j=0;j<slices;++j){vertex(i,j);vertex(i+1,j);vertex(i,j+1);vertex(i,j+1);vertex(i+1,j);vertex(i+1,j+1);}rlEnd();
 if(body==5){rlBegin(RL_TRIANGLES);for(int j=0;j<96;++j){auto v=[&](int k,float r){double a=2*p*k/96;rlColor4ub(166,150,121,255);rlVertex3f(center.x+r*std::cos(a),center.y,center.z+r*std::sin(a));};v(j,radius*1.3f);v(j+1,radius*1.3f);v(j,radius*1.85f);v(j,radius*1.85f);v(j+1,radius*1.3f);v(j+1,radius*1.85f);}rlEnd();}
}
// Both bodies use the same camera rays and physical radii. Separate far passes
// preserve depth precision; approach geometry is approximate, not a capture solver.
inline void transferVisual(int body,double progress,double time,int vehicle,int stage,const Camera3D& local,double departureAltitude,bool showCraft=true){
 if(!validBody(body))return;
 auto g=transferCameraGeometry(body,progress,departureAltitude);
 auto drawBody=[&](int id,double distance,float direction){
  double scale=100./std::max(distance,celestial[id].radius);
  Camera3D c=local;
  auto v=[&](Vector3 p){return Vector3{float(p.x*scale),float(p.y*scale),float(p.z*scale)};};
  c.position=v(local.position);c.target=v(local.target);
  BeginMode3D(c);rlDisableDepthMask();
  transferPlanetMesh(id,{0,float(direction*distance*scale),0},float(celestial[id].radius*scale),time);
  rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();
 };
 drawBody(2,g.originDistance,-1);drawBody(body,g.destinationDistance,1);
 if(!showCraft)return;
 Camera3D c=local;double dx=c.position.x-c.target.x,dy=c.position.y-c.target.y,dz=c.position.z-c.target.z;
 float scale=float(localRenderScale(std::sqrt(dx*dx+dy*dy+dz*dz)));
 c.position={c.position.x*scale,c.position.y*scale,c.position.z*scale};c.target={c.target.x*scale,c.target.y*scale,c.target.z*scale};
 BeginMode3D(c);rlPushMatrix();rlScalef(scale,scale,scale);spacecraftVisual(vehicle,stage);rlPopMatrix();EndMode3D();
}
inline const char* transferCameraName(int mode){const char* names[]={"Chase","Reverse","Close","Side","Top","Wide","Cabin"};return names[std::clamp(mode,0,6)];}
inline void continuousTransferVisual(const Transfer& t,const TransferExecution& e,double time,int vehicle,int stage,const Camera3D& local,bool showCraft=true,const OrbitalFuelTender* tender=nullptr){
 auto g=transferSceneGeometry(t,e);
 drawInertialStars(local);
 // Keep the local camera in metre units; distant bodies use independent scaled passes.
 auto drawBody=[&](int id,Vec d){double distance=norm(d);if(!std::isfinite(distance)||distance<=0)return;double scale=100./distance;Camera3D c=local;
 
 // Preserve the viewing direction at a numerically safe camera baseline.
 // Scaling both endpoints by astronomical distances collapses the look-at vector.
 Vector3 f{local.target.x-local.position.x,local.target.y-local.position.y,local.target.z-local.position.z};
 double length=std::sqrt(double(f.x)*f.x+double(f.y)*f.y+double(f.z)*f.z);
 if(length<1e-9||!std::isfinite(distance)||distance<=0)return;
 c.position={0,0,0};c.target={float(f.x/length),float(f.y/length),float(f.z/length)};
 BeginMode3D(c);rlDisableDepthMask();transferPlanetMesh(id,{float(d.x*scale),float(d.y*scale),float(d.z*scale)},float(celestial[id].radius*scale),time);rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();};
 if(norm(g.home)>norm(g.destination)){drawBody(2,g.home);drawBody(g.body,g.destination);}else{drawBody(g.body,g.destination);drawBody(2,g.home);}
 if(!showCraft)return;
 Camera3D c=local;double dx=c.position.x-c.target.x,dy=c.position.y-c.target.y,dz=c.position.z-c.target.z;float scale=float(localRenderScale(std::sqrt(dx*dx+dy*dy+dz*dz)));c.position={c.position.x*scale,c.position.y*scale,c.position.z*scale};c.target={c.target.x*scale,c.target.y*scale,c.target.z*scale};BeginMode3D(c);rlPushMatrix();rlScalef(scale,scale,scale);if(tender)drawOrbitalTender(*tender);rlRotatef(float(std::atan2(g.forward.x,g.forward.z)*180/pi),0,1,0);rlRotatef(float(std::acos(std::clamp(g.forward.y,-1.,1.))*180/pi),1,0,0);spacecraftVisual(vehicle,stage);rlPopMatrix();EndMode3D();
}

}
