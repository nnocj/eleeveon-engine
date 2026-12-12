#include "SceneRenderInternal.hpp"
#include "eleeveon/engine/InlandTransportRoute.hpp"
#include <algorithm>
#include "rlgl.h"
#include <cmath>
#include <unordered_map>
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/RoadEdgeSafety.hpp"
#include "eleeveon/engine/RoadRetaining.hpp"
#include "eleeveon/engine/RoadTunnel.hpp"
namespace labadi {
namespace {
void doubleSidedQuad(Vector3 p,Vector3 q,Vector3 r,Vector3 s,Color c){
 rlCheckRenderBatchLimit(12);rlBegin(RL_TRIANGLES);rlColor4ub(c.r,c.g,c.b,c.a);
 for(auto v:{p,q,r,p,r,s,r,q,p,s,r,p})rlVertex3f(v.x,v.y,v.z);
 rlEnd();
}
}
void terrainRoad(const eleeveon::engine::RoadSurface& profile,const AtlasRoad& road,const Terrain& terrain,const std::vector<eleeveon::engine::RoadSurface>& profiles,size_t owner,float light,bool lamps,float wet,const eleeveon::engine::ViewCulling& view){
 using namespace eleeveon::engine;
 const auto& sections=profile.sections;if(sections.size()<2)return;
 bool bridge=road.level>0, gravel=road.kind=="gravel", heavyTransfer=road.id==space::inlandTransportRoadId;float w=profile.width;
 auto tint=[&](Color c){return Color{(unsigned char)(c.r*light),(unsigned char)(c.g*light),(unsigned char)(c.b*light),255};};
 auto vertex=[&](const RoadSection& s,float offset,float lift){auto p=roadEdge(s,offset);return Vector3{p.x*S,profile.heights[&s-sections.data()]+lift,p.z*S};};
 auto band=[&](const RoadSection& a,const RoadSection& b,float lo,float hi,float lift,Color color){auto p=vertex(a,lo,lift),q=vertex(b,lo,lift),r=vertex(b,hi,lift),s=vertex(a,hi,lift);doubleSidedQuad(p,q,r,s,color);};
 // Immutable road profiles: cache static segment bounds and support decisions lazily.
 struct Segment { CullVec center; float radius; int support=-1; float base=0; bool junction=false; bool junctionReady=false; int covered=-1; int portal[2]={-1,-1}; int retaining[2]={-1,-1}; RetainingFace faces[2]{}; int hazard[2]={-1,-1}; };
 static std::unordered_map<const RoadSurface*,std::vector<Segment>> cache;
 auto& segments=cache[&profile];
 if(segments.empty()){
  segments.resize(sections.size());
  for(size_t i=1;i<sections.size();++i){
   auto a=vertex(sections[i-1],0,0),b=vertex(sections[i],0,0);
   segments[i].center={(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f};
   segments[i].radius=.5f*std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z))+w*S+12.f;
  }
 }
 // Skip entire distant blocks before testing individual segments.
 float maxExtra=0;
 // Conservative bound includes segment length and elevation; compute once per road.
 static std::unordered_map<const RoadSurface*,float> extraCache;
 auto extra=extraCache.find(&profile);if(extra==extraCache.end()){for(size_t j=1;j<segments.size();++j)maxExtra=std::max(maxExtra,segments[j].radius+std::max(0.f,segments[j].center.y)+20.f);extra=extraCache.emplace(&profile,maxExtra).first;}
 static thread_local std::vector<size_t> candidates; candidates.clear(); if(view.ortho){candidates.reserve(sections.size());for(size_t j=1;j<sections.size();++j)candidates.push_back(j);}else{Point2 q{view.origin.x/S,view.origin.z/S};profile.visitSegments(q,q,(roadViewRange(renderQuality())+extra->second)/S,[&](size_t j){candidates.push_back(j);});}
 for(size_t i:candidates){auto& a=sections[i-1];auto& b=sections[i];auto& cached=segments[i];
 float radius=cached.radius+std::max(0.f,cached.center.y)+20.f;
 float dx=cached.center.x-view.origin.x,dz=cached.center.z-view.origin.z;
 float range=roadViewRange(renderQuality())+radius;
 if(!view.ortho && dx*dx+dz*dz>range*range)continue;
 if(!view.visible(cached.center,radius))continue;
 if(!cached.junctionReady && (view.ortho || dx*dx+dz*dz<=350.f*350.f)){
 auto va=vertex(a,0,0),vb=vertex(b,0,0);
   // Suppress raised shoulders and lane paint throughout shared at-grade pavement.
   for(size_t k=0;k<profiles.size()&&!segments[i].junction;++k){
    if(k==owner)continue; const auto& other=profiles[k];
    auto mid=Point2{(va.x+vb.x)/(2*S),(va.z+vb.z)/(2*S)};
    float reach=(w+other.width)*.5f+20.f+std::hypot(va.x-vb.x,va.z-vb.z)/(2*S);
    other.visitSegments(mid,mid,reach,[&](size_t j){if(segments[i].junction)return;
     auto c=other.sections[j-1].center,d=other.sections[j].center;
     if(segmentDistance(mid,c,d)<=reach && std::abs((va.y+vb.y)*.5f-(other.heights[j-1]+other.heights[j])*.5f)<.65f){segments[i].junction=true;}
    });
   }
 cached.junctionReady=true;
 }
 band(a,b,-w/2,w/2,0,tint(gravel?Color{155,132,99,255}:Color{(unsigned char)(65-20*wet),(unsigned char)(70-20*wet),(unsigned char)(74-18*wet),255}));
 if(!bridge && cached.covered<0)cached.covered=coveredRoadSection(profile,terrain,i);
 if(!bridge && cached.covered){
 float edge=w/2+5.f;
 band(a,b,-edge,-w/2,0.f,tint({65,70,74,255}));band(a,b,w/2,edge,0.f,tint({65,70,74,255}));
 band(a,b,-edge,edge,5.5f,tint({100,103,105,255}));
 for(float side:{-1.f,1.f})doubleSidedQuad(vertex(a,side*edge,0),vertex(b,side*edge,0),vertex(b,side*edge,5.5f),vertex(a,side*edge,5.5f),tint({160,162,158,255}));
 for(bool end:{false,true}){if(cached.portal[end]<0)cached.portal[end]=tunnelPortal(profile,terrain,i,end);if(!cached.portal[end])continue;
 const auto& section=end?b:a;
 auto face=[&](float lo,float hi,float low,float high){doubleSidedQuad(vertex(section,lo,low),vertex(section,hi,low),vertex(section,hi,high),vertex(section,lo,high),tint({135,138,136,255}));};
 face(-edge-3,-edge,0,6.3f);face(edge,edge+3,0,6.3f);face(-edge,edge,5.5f,6.3f);
 // Directional chevrons on the portal lintel, facing incoming lanes.
 for(float lane:{-1.f,1.f}){float x=lane*w*.25f;float offset=end?-.03f:.03f;
 auto v=[&](float lateral,float y){auto p=vertex(section,lateral,y);p.x+=section.normal.z*offset;p.z-=section.normal.x*offset;return p;};
 auto l=v(x-5.f,6.05f),m=v(x,5.75f),r=v(x+5.f,6.05f);
 DrawLine3D(l,m,GREEN);DrawLine3D(m,r,GREEN);}
 // High-contrast portal clearance markers, outside the traffic envelope.
 for(float side:{-1.f,1.f})for(int stripe=0;stripe<6;++stripe){
 float lo=side<0?-edge-2.4f:edge+.4f;
 doubleSidedQuad(vertex(section,lo,.4f+stripe*.8f),vertex(section,lo+2.f,.4f+stripe*.8f),vertex(section,lo+2.f,.8f+stripe*.8f),vertex(section,lo,.8f+stripe*.8f),stripe%2?Color{35,35,35,255}:Color{245,195,45,255});
 }

 }
 band(a,b,-.8f,.8f,.04f,tint({238,213,115,255}));
 for(float side:{-1.f,1.f}){band(a,b,side*(w/2-5)-.7f,side*(w/2-5)+.7f,.04f,{220,220,210,255});if(i%2)band(a,b,side*w/4-.6f,side*w/4+.6f,.04f,{220,220,210,255});}
 if(i%4==0){auto p=vertex(b,0,5.3f);DrawCube(p,1.2f,.15f,.5f,{255,239,185,255});}
 continue;
 }
 if(!view.ortho && dx*dx+dz*dz>350.f*350.f){if(bridge)band(a,b,-w/2,w/2,-.5f,tint({110,112,110,255}));continue;}
 if(!gravel && !cached.junction && i%12==0){auto p=vertex(b,w/2+12,0);DrawCylinderEx(p,{p.x,p.y+7,p.z},.12f,.18f,6,tint({115,120,125,255}));DrawCube({p.x,p.y+7,p.z},1.1f,.25f,.65f,lamps?Color{255,231,155,255}:GRAY);if(lamps)band(a,b,-w/2,w/2,.025f,{113,106,78,255});}
 // Support raised sections, including grade-limited embankments.
 if(i%4==0){auto p=vertex(b,0,-.5f);if(cached.support<0){cached.base=terrain.height({p.x/S,p.z/S});cached.support=roadSupportAllowed(profiles,owner,i,cached.base)?1:0;}float base=cached.base;if(cached.support){DrawCube({p.x,(p.y+base)/2,p.z},2.f,p.y-base,2.f,tint({135,135,129,255}));DrawCube({p.x,base+.25f,p.z},2.f,.5f,2.f,tint({110,112,108,255}));DrawCube({p.x,p.y-.25f,p.z},2.f,.5f,2.f,tint({155,155,148,255}));}}
 if(!gravel && !cached.junction && i%75==20){auto p=vertex(b,w/2+35,0);DrawCube({p.x,p.y+3,p.z},.3f,6,.3f,GRAY);DrawCube({p.x,p.y+6,p.z},6,2.5f,.3f,lamps?Color{210,220,190,255}:Color{55,115,105,255});}
 if(!gravel && !cached.junction && i%90==40){auto p=vertex(b,w/2+20,0);DrawCube({p.x,p.y+2,p.z},.15f,4,.15f,GRAY);DrawCube({p.x,p.y+4,p.z},1.4f,.9f,.15f,Color{40,110,80,255});}
 if(bridge){band(a,b,-w/2,w/2,-.5f,tint({110,112,110,255}));for(float edge:{-w/2,w/2}){auto p=vertex(a,edge,0),q=vertex(b,edge,0),r=vertex(b,edge,-.5f),v=vertex(a,edge,-.5f);doubleSidedQuad(p,q,r,v,GRAY);}}
 if(!bridge && !cached.junction)for(float side:{-1.f,1.f}){int slot=side>0;auto& f=cached.faces[slot];if(cached.retaining[slot]<0)cached.retaining[slot]=retainingFace(profile,terrain,i,side,f);
 if(cached.retaining[slot])doubleSidedQuad({f.a.x*S,f.topA,f.a.z*S},{f.b.x*S,f.topB,f.b.z*S},{f.b.x*S,f.baseB,f.b.z*S},{f.a.x*S,f.baseA,f.a.z*S},tint({145,142,132,255}));}
 if(heavyTransfer && sections.back().distance-a.distance<350.f){
  for(float side:{-1.f,1.f}){float edge=side*80.f;band(a,b,edge-1.8f,edge+1.8f,.045f,tint({250,202,40,255}));}
  if(sections.back().distance-a.distance>140.f&&sections.back().distance-b.distance<=140.f)band(a,b,-80.f,80.f,.05f,tint({250,202,40,255}));
 }
 if(gravel || cached.junction)continue;
 for(float sign:{-1.f,1.f}){float edge=sign*w/2;band(a,b,std::min(edge,edge+sign*20),std::max(edge,edge+sign*20),.12f,tint({175,174,164,255}));float line=sign*(w/2-4);band(a,b,line-1,line+1,.035f,tint({230,230,218,255}));
 int slot=sign>0;if(roadBarrierSegment(profile,i)&&cached.hazard[slot]<0)cached.hazard[slot]=bridge||hazardousRoadEdge(profile,terrain,i,sign);
 if(cached.hazard[slot]>0){auto p=vertex(a,edge,.2f),q=vertex(b,edge,.2f);p.y+=1;q.y+=1;DrawCylinderEx(p,q,.13f,.13f,5,tint({182,185,184,255}));auto foot=vertex(a,edge,.12f);DrawCylinderEx(foot,p,.10f,.10f,5,tint({150,155,154,255}));if(i+2==sections.size()){auto end=vertex(b,edge,.12f);DrawCylinderEx(end,q,.10f,.10f,5,tint({150,155,154,255}));}}}
 band(a,b,-1.1f,1.1f,.04f,tint({238,213,115,255}));
 if(i%2)for(int side:{-1,1}){int lanes=side>0?road.forward:road.backward;for(int lane=1;lane<lanes;++lane){float offset=side*(w/2-4)*lane/lanes;band(a,b,offset-.65f,offset+.65f,.04f,tint({230,230,218,255}));}}

 }
}
void strip(Vector2 a,Vector2 b,float width,float y,Color c){
 float dx=b.x-a.x,dz=b.y-a.y,l=std::hypot(dx,dz);if(l<.01f)return;
 Vector2 n{-dz/l*width/2,dx/l*width/2};
 auto p=point({a.x+n.x,a.y+n.y},y),q=point({b.x+n.x,b.y+n.y},y),r=point({b.x-n.x,b.y-n.y},y),s=point({a.x-n.x,a.y-n.y},y);
 doubleSidedQuad(p,q,r,s,c);
}

}
