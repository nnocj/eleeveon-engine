#pragma once
#include "OrbitalFuelTender.hpp"
#include "raylib.h"
namespace eleeveon::engine::space {
inline void drawOrbitalTender(const OrbitalFuelTender& t){
 if(!t.active())return;
 const float x=float(t.range);const Color hull{198,211,220,255};
 DrawCylinder({x,1,0},1.7f,1.7f,7,10,hull);DrawCylinder({x,8,0},.8f,1.7f,1.5f,10,GRAY);
 DrawCylinder({x,-.4f,0},.85f,.85f,1.4f,10,DARKGRAY);DrawCube({x,4,0},4,.35f,3,GRAY);
 // Panels on the outward side leave the approach and docking corridor clear.
 DrawCube({x+4,4,0},5,.12f,2.4f,{36,73,136,255});for(int i=0;i<5;++i)DrawLine3D({x+1.5f+i,4.08f,-1.2f},{x+1.5f+i,4.08f,1.2f},SKYBLUE);
 DrawSphereEx({x-1.7f,4,0},.25f,6,8,t.phase==OrbitalFuelTender::Phase::Connected?GREEN:YELLOW);
 if(t.phase==OrbitalFuelTender::Phase::Connected){DrawCylinderEx({x-1.7f,4,0},{2.2f,4,0},.11f,.11f,8,ORANGE);}
}
}
