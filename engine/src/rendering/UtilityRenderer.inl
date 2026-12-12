#include "eleeveon/engine/UtilityGeometry.hpp"
namespace labadi {
static void renderUtilities(const Atlas& atlas,const Terrain& terrain,const std::vector<eleeveon::engine::RoadSurface>& profiles,Vector3 camera,bool lamps,float light){
 using namespace eleeveon::engine;
 auto tint=[&](Color c){return Color{(unsigned char)(c.r*light),(unsigned char)(c.g*light),(unsigned char)(c.b*light),255};};
 auto near=[&](Vector3 p,float range){return std::hypot(p.x-camera.x,p.z-camera.z)<range;};
 for(size_t r=0;r<profiles.size();++r){const auto& road=atlas.roads()[r];const auto& p=profiles[r];if(road.level!=0||road.kind=="rail_tunnel")continue;
 bool wood=road.kind=="gravel";auto spec=utilityPole(wood);Vector3 previous{};bool valid=false;float last=-10000;
 for(size_t i=0;i<p.sections.size();++i){const auto& s=p.sections[i];if((s.distance-last)*S<35)continue;last=s.distance;auto q=roadEdge(s,p.width/2+30);Vector3 base{q.x*S,terrain.height(q),q.z*S};if(base.y<.1f){valid=false;continue;}Vector3 top{base.x,base.y+spec.height,base.z};
 if(near(base,220)){DrawCylinderEx(base,top,spec.radius*.65f,spec.radius,6,tint(wood?BROWN:GRAY));DrawCube(top,spec.arm*2,.14f,.18f,tint(DARKGRAY));if(near(base,100)){for(float x:{-spec.arm,0.f,spec.arm})DrawCylinderEx({top.x+x,top.y,top.z},{top.x+x,top.y+.3f,top.z},.09f,.09f,5,tint(BEIGE));}if(i%5==0)DrawCube({base.x,top.y-2,base.z},.8f,1.1f,.65f,tint(GRAY));}
 // Roadside service furniture, offset away from the carriageway.
 if(near(base,120)){auto edge=roadEdge(s,p.width/2+45);Vector3 f{edge.x*S,terrain.height(edge),edge.z*S};if(f.y>.1f){
 DrawCube({f.x,f.y+.35f,f.z},.48f,.7f,.48f,tint(DARKGREEN));DrawCube({f.x,f.y+.73f,f.z},.55f,.08f,.55f,tint(DARKGRAY));
 if(i%4==0){DrawCylinderEx(f,{f.x,f.y+6,f.z},.08f,.12f,6,tint(GRAY));DrawCube({f.x,f.y+6,f.z},1.2f,.09f,.65f,tint(DARKBLUE));DrawCube({f.x,f.y+5.8f,f.z},.35f,.12f,.25f,lamps?RAYWHITE:tint(GRAY));}
 // Small roadside shelter and open gutter modules.
 if(i%12==0 && !wood){DrawCube({f.x,f.y+.12f,f.z},3,.24f,1.5f,tint(GRAY));for(float dx:{-1.3f,1.3f})for(float dz:{-.6f,.6f})DrawCube({f.x+dx,f.y+1.35f,f.z+dz},.12f,2.5f,.12f,tint(DARKGRAY));DrawCube({f.x,f.y+2.65f,f.z},3.3f,.15f,1.8f,tint(DARKBLUE));DrawCube({f.x,f.y+.55f,f.z+.45f},2.5f,.15f,.4f,tint(BROWN));}
 if(!wood){auto g=roadEdge(s,p.width/2+8);Vector3 a{g.x*S,terrain.height(g),g.z*S};if(a.y>.1f){DrawCube({a.x,a.y+.04f,a.z},.65f,.08f,2,tint(DARKGRAY));for(float dx:{-.37f,.37f})DrawCube({a.x+dx,a.y+.15f,a.z},.12f,.3f,2,tint(GRAY));}}
 if(i%9==0){DrawCylinderEx(f,{f.x,f.y+2.2f,f.z},.85f,.85f,12,tint(DARKBLUE));DrawCylinderEx({f.x,f.y+2.2f,f.z},{f.x,f.y+2.35f,f.z},.55f,.85f,12,tint(GRAY));}
 }}
 if(valid&&std::hypot(top.x-previous.x,top.z-previous.z)<65&& (near(top,240)||near(previous,240))){for(float x:{-spec.arm,0.f,spec.arm}){Vector3 a{previous.x+x,previous.y+.3f,previous.z};for(int j=1;j<=6;++j){float t=j/6.f;Vector3 b{previous.x+(top.x-previous.x)*t+x,cableHeight(previous.y+.3f,top.y+.3f,t,1.1f),previous.z+(top.z-previous.z)*t};DrawLine3D(a,b,tint(DARKGRAY));a=b;}}}previous=top;valid=true;
 }
 if(r%7!=0||p.sections.size()<3)continue;auto q=roadEdge(p.sections[p.sections.size()/2],p.width/2+180);Vector3 b{q.x*S,terrain.height(q),q.z*S};if(b.y<.1f||!near(b,350))continue;float h=28;Color metal=tint(GRAY);for(int k=0;k<5;++k){float t=k/5.f,u=(k+1)/5.f,w=towerWidth(h,t)/2,v=towerWidth(h,u)/2;for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){Vector3 a{b.x+x*w,b.y+h*t,b.z+z*w},c{b.x+x*v,b.y+h*u,b.z+z*v};DrawCylinderEx(a,c,.09f,.09f,4,metal);if(near(b,180))DrawLine3D(a,{b.x-x*v,c.y,c.z},metal);}}for(float x:{-1.f,1.f})DrawCube({b.x+x*.7f,b.y+h-1,b.z},.3f,2.4f,.55f,tint(RAYWHITE));DrawCube({b.x+2,b.y+.7f,b.z},1.2f,1.4f,.8f,metal);if(near(b,180)){DrawCylinderEx({b.x,b.y+h-4,b.z},{b.x,b.y+h-4,b.z+.4f},.65f,.35f,12,tint(RAYWHITE));}
 // Separate transmission and substation demonstration assets.
 if(r%14==0){auto q2=roadEdge(p.sections[p.sections.size()/2],p.width/2+300);Vector3 e{q2.x*S,terrain.height(q2),q2.z*S};if(e.y>.1f&&near(e,350)){float ph=22;for(float dx:{-1.f,1.f})for(float dz:{-1.f,1.f}){Vector3 a{e.x+dx*2,e.y,e.z+dz*2},c{e.x+dx*.45f,e.y+ph,e.z+dz*.45f};DrawCylinderEx(a,c,.12f,.12f,4,metal);DrawLine3D(a,{e.x-dx*.45f,c.y,c.z},metal);}for(float y:{14.f,18.f,21.f}){DrawCube({e.x,e.y+y,e.z},8,.2f,.25f,metal);for(float dx:{-3.5f,3.5f})DrawCube({e.x+dx,e.y+y-.4f,e.z},.18f,.8f,.18f,tint(BEIGE));}DrawCube({e.x+5,e.y+.15f,e.z},5,.3f,4,metal);DrawCube({e.x+5,e.y+1.1f,e.z},2,1.8f,1.5f,tint(DARKGRAY));for(float dx:{-0.6f,0.f,.6f})DrawCylinderEx({e.x+5+dx,e.y+2,e.z},{e.x+5+dx,e.y+2.8f,e.z},.12f,.12f,6,tint(BEIGE));}}
 if(near(b,120)){DrawCylinderEx({b.x-2,b.y+1,b.z},{b.x-2,b.y+2,b.z},.07f,.07f,6,metal);DrawCylinderEx({b.x-2,b.y+2,b.z},{b.x-2,b.y+2.35f,b.z+.35f},.55f,.12f,12,tint(RAYWHITE));}
 if(lamps)DrawSphere({b.x,b.y+h+.2f,b.z},.15f,RED);
 }
}
}
