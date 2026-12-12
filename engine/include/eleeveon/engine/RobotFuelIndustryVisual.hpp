#pragma once
#include "RobotFuelIndustry.hpp"
#include "SurfaceExploration.hpp"
#include "raylib.h"
namespace eleeveon::engine::space {
// Representative local outpost, using the existing terrain sampler. All other
// robots are aggregated in the industrial model, not instantiated as NPCs.
inline void drawRobotFuelOutpost(const SurfaceExploration& s,const RobotFuelSite& site,double time){
 if(!validBody(s.body)||!celestial[s.body].solid)return;
 auto near=[&](float x,float z){return std::hypot(s.x-x,s.z-z)<40.;};
 auto ground=[&](float x,float z){return float(s.height(x,z));};
 const Color steel{150,165,177,255},yellow{222,161,56,255},panel{44,76,120,255};
 // Keep the lander and player spawn at the origin clear.
 if(near(17,14)){
  float y=ground(17,14);DrawCube({17,y+.5f,14},4,1,4,DARKGRAY);
  DrawCube({17,y+2.5f,14},.7f,4,.7f,steel);
  DrawCube({15.6f,y+4.2f,14},3.5f,.45f,.6f,yellow);
  float motion=site.reserve>0&&site.robots&&site.raw<RobotFuelSite::rawCapacity?float(std::sin(time*2)*.45):0;
  DrawCylinder({14.2f,y+1.3f+motion,14},.3f,.25f,2,8,steel);
  DrawCube({19,y+1,14},1.3f,1.4f,2,yellow);
 }
 if(near(29,14)){
  float y=ground(29,14);DrawCube({29,y+.45f,14},6,.9f,5,DARKGRAY);
  DrawCube({29,y+2,14},4.5f,2.8f,3.2f,steel);
  DrawCylinder({27.8f,y+3.3f,14},.35f,.35f,1.8f,8,GRAY);
  DrawCube({29,y+3.6f,14},4,.15f,2,panel);
  DrawSphereEx({31.2f,y+2.5f,12.3f},.17f,6,8,site.raw>0&&site.robots?GREEN:YELLOW);
  for(int k=0;k<2;++k){float x=33+2.2f*k,gy=ground(x,14);DrawCylinder({x,gy,14},.8f,.8f,2.5f,10,steel);DrawSphereEx({x,gy+2.5f,14},.8f,6,10,steel);}
 }
 for(int k=0;k<2&&site.robots>unsigned(k);++k){
  float t=site.reserve>0&&site.raw<RobotFuelSite::rawCapacity?float(.5+.5*std::sin(time*.22+k*3.14159)):0;
  float x=18+10*t,z=10.f+k*2.2f;if(!near(x,z))continue;float y=ground(x,z);
  DrawCube({x,y+.6f,z},1.65f,.55f,1.1f,yellow);DrawCube({x,y+1.1f,z},.6f,.55f,.6f,steel);
  DrawSphereEx({x,y+1.45f,z},.12f,5,6,SKYBLUE);
  for(float dx:{-.58f,.58f})for(float dz:{-.64f,.64f})DrawSphereEx({x+dx,y+.3f,z+dz},.27f,6,8,DARKGRAY);
 }
}
}
