#pragma once
#include "CabinState.hpp"
#include "Aerospace.hpp"
#include "raylib.h"
#include "rlgl.h"
#include "OrbitalGlobeVisual.hpp"
#include "TransferVisual.hpp"
#include <cmath>
namespace eleeveon::engine::space {
inline void drawCabin(const CabinState& cabin,const Flight& f,int destination=-1,double progress=0,double days=0,const Transfer* transfer=nullptr,const TransferExecution* execution=nullptr){
 ClearBackground({9,15,24,255}); Camera3D c{}; c.position={cabin.x,1.45f,cabin.z}; c.target={cabin.x+std::cos(cabin.pitch)*std::sin(cabin.yaw),1.45f+std::sin(cabin.pitch),cabin.z+std::cos(cabin.pitch)*std::cos(cabin.yaw)}; c.up={0,1,0};c.fovy=65;c.projection=CAMERA_PERSPECTIVE;
 if(transfer&&execution&&destination>=0)continuousTransferVisual(*transfer,*execution,days,f.vehicle,f.stage,c,false);else if(destination>=0)transferVisual(destination,progress,days,f.vehicle,f.stage,c,f.altitude(),false);else physicalGlobeVisual(c,f.planet,f.p,f.time);
 BeginMode3D(c);
 DrawCube({0,-.1f,0},3,.2f,5,GRAY); DrawCube({0,2.5f,0},3,.15f,5,LIGHTGRAY);
 for(float s:{-1.f,1.f}){DrawCube({s*1.5f,.5f,0},.15f,1.f,5,LIGHTGRAY);DrawCube({s*1.5f,2.2f,0},.15f,.6f,5,LIGHTGRAY);for(float z:{-2.4f,0.f,2.4f})DrawCube({s*1.5f,1.45f,z},.15f,.9f,.18f,LIGHTGRAY);DrawCube({s*1.2f,.7f,.4f},.45f,1,2,DARKGRAY);for(int i=0;i<4;++i)DrawCube({s*.96f,1.05f,-.3f+i*.35f},.03f,.13f,.18f,i==0?LIME:SKYBLUE);DrawCube({s*.8f,.45f,-1.5f},.65f,.2f,.65f,DARKGRAY);DrawCube({s*.8f,.9f,-1.85f},.65f,.9f,.15f,GRAY);}
 DrawCube({0,.65f,1.8f},2.8f,1.3f,.6f,DARKGRAY);for(int i=-1;i<=1;++i){DrawCube({i*.83f,1.12f,1.47f},.7f,.38f,.04f,{18,65,75,255});DrawCube({i*.83f,1.12f,1.44f},.5f*float(std::clamp(f.throttle,0.,1.)),.05f,.02f,LIME);}
 DrawCube({0,2.25f,1.9f},3,.4f,.2f,GRAY);DrawCube({0,1.75f,2.05f},.12f,.65f,.15f,GRAY);DrawCube({0,1.2f,-2.5f},3,2.4f,.15f,GRAY);EndMode3D();
}
}
