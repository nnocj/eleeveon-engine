#pragma once
#include "AircraftDesign.hpp"
#include "AviationLighting.hpp"
#include "raylib.h"
#include "rlgl.h"
namespace eleeveon::engine::aviation {
inline void doubleTriangle(Vector3 a,Vector3 b,Vector3 c,Color col){DrawTriangle3D(a,b,c,col);DrawTriangle3D(a,c,b,col);}
inline void quad(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color col){doubleTriangle(a,b,c,col);doubleTriangle(a,c,d,col);}
inline void wing(float sign,float root,float tip,float leading,float chord,float sweep,float rise,Color col){Vector3 a{sign*root,0,leading},b{sign*tip,rise,leading-sweep},c{sign*tip,rise,leading-sweep-chord*.48f},d{sign*root,0,leading-chord};quad(a,b,c,d,col);float t=.08f*chord;Vector3 aa{a.x,a.y-t,a.z},bb{b.x,b.y-t,b.z},cc{c.x,c.y-t,c.z},dd{d.x,d.y-t,d.z};quad(aa,dd,cc,bb,LIGHTGRAY);quad(a,aa,bb,b,col);quad(d,c,cc,dd,col);quad(b,bb,cc,c,col);}
inline void exterior(Model model,bool close,bool gear,float flaps,float throttle,double seconds,AviationLights l){
 auto d=design(model);auto rings=fuselage(d);int n=ringSegments(close);constexpr float tau=6.28318530718f;Color body{227,231,233,255},accent{45,94,137,255};
 auto v=[&](Ring r,int i){float a=tau*i/n;return Vector3{r.rx*std::cos(a),r.ry*std::sin(a),r.z};};
 for(size_t j=0;j+1<rings.size();++j)for(int i=0;i<n;++i){Color c=(i>=n/2)?Color{185,196,203,255}:body;quad(v(rings[j],i),v(rings[j+1],i),v(rings[j+1],i+1),v(rings[j],i+1),c);}
 for(int i=0;i<n;++i){doubleTriangle({0,0,rings.front().z},v(rings.front(),i),v(rings.front(),i+1),body);doubleTriangle({0,0,rings.back().z},v(rings.back(),i),v(rings.back(),i+1),body);}
 float half=d.span*.5f;
 for(float s:{-1.f,1.f}){wing(s,d.radius*.65f,half,d.wingChord*.53f,d.wingChord,d.prop?.45f:3.8f,d.prop?.12f:.7f,body);rlPushMatrix();rlTranslatef(0,0,-d.wingChord*.40f);rlRotatef(-std::clamp(flaps,0.f,1.f)*35,1,0,0);wing(s,d.radius*.85f,half*.72f,0,d.wingChord*.25f,d.prop?.3f:2.1f,.1f,LIGHTGRAY);rlPopMatrix();wing(s,d.radius*.35f,half*.28f,-d.length*.33f,d.length*.14f,d.length*.045f,.1f,accent);}
 quad({0,0,-d.length*.28f},{0,d.radius*2.3f,-d.length*.40f},{0,d.radius*2.3f,-d.length*.47f},{0,0,-d.length*.48f},accent);
 if(d.prop){DrawSphereEx({0,0,d.length*.5f},.19f,6,8,GRAY);rlPushMatrix();rlTranslatef(0,0,d.length*.5f+.08f);rlRotatef(float(std::fmod(seconds*360*(.2+throttle*12),360.)),0,0,1);DrawCube({0,0,0},.13f,1.65f,.06f,DARKGRAY);rlPopMatrix();}
 else for(float s:{-1.f,1.f}){float x=s*half*.39f,y=-d.radius*.76f,z=d.wingChord*.35f;rlPushMatrix();rlTranslatef(x,y,z);rlRotatef(90,1,0,0);DrawCylinder({0,-1.5f,0},d.radius*.47f,d.radius*.44f,3,close?12:6,LIGHTGRAY);DrawCylinder({0,1.46f,0},d.radius*.34f,d.radius*.34f,.06f,close?12:6,DARKGRAY);rlPopMatrix();}
 if(close){for(float s:{-1.f,1.f}){float x=s*d.radius*.99f;for(int row=0;row<(d.prop?2:(d.cargo?0:18));++row){float z=seatZ(d,row);DrawCube({x,.24f*d.radius,z},.08f,.29f*d.radius,d.prop?.45f:.38f,l.cabin?Color{225,208,147,255}:Color{39,65,83,255});}DrawCube({s*d.radius*.66f,.36f*d.radius,d.length*.37f},d.radius*.20f,d.radius*.36f,d.length*.095f,{38,68,87,255});}}
 if(gear){float rad=wheelRadius(d),y=wheelCentreY(d);for(float s:{-1.f,1.f}){float x=s*(d.prop?1.12f:d.radius*1.12f);DrawLine3D({x,0,-d.length*.12f},{x,y,-d.length*.12f},GRAY);DrawSphereEx({x,y,-d.length*.12f},rad,6,8,DARKGRAY);}DrawLine3D({0,0,d.length*.32f},{0,y,d.length*.32f},GRAY);DrawSphereEx({0,y,d.length*.32f},rad*.83f,6,8,DARKGRAY);}
 auto lamp=[](Vector3 p,Color c){DrawSphereEx(p,.12f,5,6,c);};if(l.navigation){lamp({-half,d.prop?.12f:.7f,d.wingChord*.53f-(d.prop?.45f:3.8f)-d.wingChord*.24f},RED);lamp({half,d.prop?.12f:.7f,d.wingChord*.53f-(d.prop?.45f:3.8f)-d.wingChord*.24f},GREEN);lamp({0,0,-d.length*.5f},WHITE);}if(l.strobe){lamp({-half,.16f,-.3f},WHITE);lamp({half,.16f,-.3f},WHITE);}if(l.beacon)lamp({0,d.radius,0},RED);if(l.landing){lamp({-d.radius,0,d.wingChord*.5f},WHITE);lamp({d.radius,0,d.wingChord*.5f},WHITE);}if(l.taxi)lamp({0,-d.radius,d.length*.35f},WHITE);
}
inline void cabin(Model model,bool cockpit){auto d=design(model);Color trim{197,202,206,255},seat{55,75,101,255};float floor=-d.radius*.82f;DrawCube({0,floor-.04f,0},d.radius*1.6f,.08f,d.length*.69f,GRAY);for(float s:{-1.f,1.f}){for(int row=0;row<d.rows;++row){float z=seatZ(d,row);DrawCube({s*d.radius*.91f,floor+.13f,z},.05f,.32f,d.prop?.90f:.74f,trim);DrawCube({s*d.radius*.88f,.24f*d.radius,z},.05f,.30f*d.radius,d.prop?.45f:.36f,{104,161,196,150});}if(!d.prop)DrawCube({s*d.radius*.65f,d.radius*.66f,0},.43f,.3f,d.length*.59f,trim);}
 for(int r=0;r<d.rows;++r)for(int i=0;i<d.seatsAcross;++i){if(cockpit&&d.prop&&r==0)continue;float x=seatX(d,i),z=seatZ(d,r),w=d.prop?.43f:.46f;DrawCube({x,floor+.17f,z},w,.16f,.40f,seat);DrawCube({x,floor+.40f,z-.21f},w,.48f,.10f,seat);}
 if(cockpit){DrawCube({0,-.22f,1.75f},1.20f,.33f,.26f,{39,47,55,255});for(int i=-2;i<=2;++i){DrawSphereEx({i*.20f,-.12f,1.60f},.075f,6,8,{13,23,30,255});DrawLine3D({i*.20f,-.12f,1.53f},{i*.20f+.04f,-.08f,1.53f},GREEN);}DrawCube({-.31f,-.33f,1.30f},.32f,.07f,.08f,DARKGRAY);DrawCube({.06f,-.31f,1.35f},.07f,.20f,.07f,GRAY);}
}
}
