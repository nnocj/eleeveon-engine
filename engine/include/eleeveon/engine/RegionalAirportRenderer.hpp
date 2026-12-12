#pragma once
#include "ContinentalAirportServices.hpp"
#include "AircraftVisual.hpp"
#include "raylib.h"
#include "rlgl.h"
namespace eleeveon::engine::planet::infrastructure {
// One airport mesh layout for airborne and on-foot views, using the same
// geographic footprint as the map and contact system.
inline void drawRegionalAirport(const Site& site,const Frame& f,double epoch,double daylight,bool rampDetail){
 auto point=[&](double x,double z,double h){auto q=f.local(position(Planet{},at(site,x,z,h)));return Vector3{float(q.x),float(q.y),float(q.z)};};
 auto patch=[&](double x,double z,double w,double d,double h,Color color){int nx=std::max(1,int(std::ceil(w/80))),nz=std::max(1,int(std::ceil(d/80)));for(int j=0;j<nz;++j)for(int i=0;i<nx;++i){double a=x-w/2+w*i/nx,b=x-w/2+w*(i+1)/nx,c=z-d/2+d*j/nz,e=z-d/2+d*(j+1)/nz;aviation::quad(point(a,c,h),point(b,c,h),point(b,e,h),point(a,e,h),color);}};
 for(auto r:surfaces(site)){Color c=r.kind==Kind::Runway?Color{55,59,63,255}:r.kind==Kind::Apron?Color{135,139,142,255}:Color{95,99,102,255};patch(r.x,r.z,r.w,r.d,.22,c);}
 for(double z=-site.runwayLength/2+100;z<site.runwayLength/2-100;z+=60){patch(runwayX,z,1.3,30,.28,RAYWHITE);patch(taxiX,z,.6,25,.32,GOLD);}
 for(double z:{-site.runwayLength/2+15,site.runwayLength/2-15})for(int i=-4;i<=4;++i)patch(runwayX+i*7,z,3,24,.34,RAYWHITE);
 if(daylight<.5){for(double z=-site.runwayLength/2;z<=site.runwayLength/2;z+=100)for(double side:{-1.,1.})DrawSphereEx(point(runwayX+side*(runwayWidth/2+2),z,.6),.55f,4,4,RAYWHITE);for(double z:{-site.runwayLength/2,site.runwayLength/2})for(int i=-4;i<=4;++i)DrawSphereEx(point(runwayX+i*10,z,.6),.65f,4,4,GREEN);}
 for(auto b:structures()){auto q=point(b.x,b.z,b.h*.5);Color c=b.kind==Kind::Terminal?Color{165,184,195,255}:b.kind==Kind::Hangar?Color{136,147,157,255}:b.kind==Kind::Commercial?Color{190,177,154,255}:Color{212,201,179,255};DrawCube(q,float(b.w),float(b.h),float(b.d),c);}
 for(size_t i=0;i<stands.size();++i){auto st=stands[i];auto d=aviation::design(st.model);auto q=point(st.x,st.z,d.gearDepth+.18);double range=std::hypot(q.x,q.z);if(range>1800)continue;patch(st.x,st.z,1,d.length+12,.29,GOLD);patch(st.x,st.z+d.length*.5+5,d.span+4,.7,.29,GOLD);rlPushMatrix();rlTranslatef(q.x,q.y,q.z);aviation::exterior(st.model,range<180,true,0,0,epoch,{false,false,false,false,false,true});rlPopMatrix();
  if(rampDetail&&range<180&&rampPhase(epoch,int(i))!=RampPhase::Ready){auto a=point(st.x+d.radius+1.5,st.z+d.length*.28,.22);for(int j=0;j<8;++j)DrawCube({a.x+j*.35f,a.y+(8-j)*.22f,a.z},.42f,(8-j)*.44f,1.4f,LIGHTGRAY);auto cart=point(st.x+d.span*.5+6,st.z+4,1.1);DrawCube(cart,2.1f,1.7f,4.2f,ORANGE);}
 }
}
}
