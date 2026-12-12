#pragma once
#include "RoadSurface.hpp"
#include "NPCSchedule.hpp"
namespace eleeveon::engine {
struct Pedestrian {size_t road=0; float distance=0; int direction=1,side=1; Point2 position{}; float heading=0,height=0,motion=0; unsigned id=0; NPCIdentity identity{}; Activity activity=Activity::Rest;};
inline float pedestrianLength(const RoadSurface& r){return r.sections.empty()?0:r.sections.back().distance*Terrain::scale;}
inline void pedestrianPose(Pedestrian& p,const RoadSurface& r){if(r.sections.size()<2)return;float d=p.distance/Terrain::scale;size_t k=std::min(r.sections.size()-1,static_cast<size_t>(std::lower_bound(r.sections.begin()+1,r.sections.end(),d,[](const auto& section,float value){return section.distance<value;})-r.sections.begin()));auto a=r.sections[k-1],b=r.sections[k];float u=std::clamp((d-a.distance)/std::max(.001f,b.distance-a.distance),0.f,1.f);auto x=roadEdge(a,p.side*(r.width/2+18)),y=roadEdge(b,p.side*(r.width/2+18));p.position={x.x+(y.x-x.x)*u,x.z+(y.z-x.z)*u};p.heading=std::atan2((y.x-x.x)*p.direction,(y.z-x.z)*p.direction);}
template<class Allowed> void pedestrianStep(Pedestrian& p,const RoadSurface& r,float dt,Allowed allowed){p.motion=0;float len=pedestrianLength(r);if(len<1)return;auto next=p;next.distance=std::clamp(p.distance+p.direction*1.4f*std::clamp(dt,0.f,.1f),0.f,len);if(next.distance==p.distance){p.direction=-p.direction;pedestrianPose(p,r);return;}pedestrianPose(next,r);if(allowed(next)){next.motion=1;p=next;}}
}
