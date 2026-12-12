#pragma once
#include "RoadEngineering.hpp"
#include "VehicleController.hpp"
namespace eleeveon::engine {
struct TrafficAgent {size_t road=0; float distance=0; int direction=1; bool finished=false; DrivenVehicle vehicle; float endpointWait=0;};
inline float trafficLength(const RoadSurface& r){return r.sections.empty()?0:r.sections.back().distance*Terrain::scale;}
inline void trafficPose(TrafficAgent& a,const RoadSurface& r){
 if(r.sections.size()<2)return; float d=a.distance/Terrain::scale; size_t k=std::min(r.sections.size()-1,static_cast<size_t>(std::lower_bound(r.sections.begin()+1,r.sections.end(),d,[](const auto& section,float value){return section.distance<value;})-r.sections.begin()));
 auto p=r.sections[k-1],q=r.sections[k];float u=std::clamp((d-p.distance)/std::max(.001f,q.distance-p.distance),0.f,1.f);auto x=roadEdge(p,r.width*.25f*a.direction),z=roadEdge(q,r.width*.25f*a.direction);
 a.vehicle.motion.x=(x.x+(z.x-x.x)*u)*Terrain::scale;a.vehicle.motion.z=(x.z+(z.z-x.z)*u)*Terrain::scale;a.vehicle.height=r.heights[k-1]+u*(r.heights[k]-r.heights[k-1]);a.vehicle.motion.heading=std::atan2((q.center.x-p.center.x)*a.direction,(q.center.z-p.center.z)*a.direction);
}
inline float trafficSpeed(float speed,float target,float dt){return speed+std::clamp(target-speed,-5.f*dt,2.f*dt);}
inline float trafficTarget(float gap,float cruise){return std::min(cruise,std::sqrt(2.f*3.f*std::max(0.f,gap-3.f)));}
inline bool trafficGreen(float heading,double time){int phase=signalPhase(time);return std::abs(std::sin(heading))>=std::abs(std::cos(heading))?phase==0:phase==3;}
inline void trafficAdvance(TrafficAgent& a,const RoadSurface& r,float dt,float gap,float cruise=12.f){dt=std::clamp(dt,0.f,.1f);float remaining=a.direction>0?trafficLength(r)-a.distance:a.distance;float target=trafficTarget(std::min(gap,remaining+3.5f),cruise);a.vehicle.motion.speed=trafficSpeed(a.vehicle.motion.speed,target,dt);float move=std::min({a.vehicle.motion.speed*dt,std::max(0.f,gap-2.f),std::max(0.f,remaining)});a.vehicle.motion.animate(dt,move,0,0,0);a.distance+=a.direction*move;trafficPose(a,r);if(remaining-move<=.05f){a.finished=true;a.vehicle.motion.speed=0;}}
// Connect only physically coincident, grade-compatible road centre lines.
// Mid-road junctions are supported; reject reverse turns and disconnected decks.
struct TrafficConnection {size_t road=0; float distance=0; int direction=1; float score=-2;};
inline TrafficConnection trafficConnection(const TrafficAgent& a,const std::vector<RoadSurface>& roads){
 TrafficConnection best; if(a.road>=roads.size())return best;
 const auto& source=roads[a.road]; if(source.sections.size()<2)return best;
 const auto& end=a.direction>0?source.sections.back():source.sections.front();
 float y=a.direction>0?source.heights.back():source.heights.front();
 for(size_t k=0;k<roads.size();++k){if(k==a.road||roads[k].serviceOnly)continue;const auto& r=roads[k];
 for(size_t i=1;i<r.sections.size();++i){const auto& p=r.sections[i-1];const auto& q=r.sections[i];
 float dx=q.center.x-p.center.x,dz=q.center.z-p.center.z,l=std::hypot(dx,dz);if(l<.001f)continue;
 float u=std::clamp(((end.center.x-p.center.x)*dx+(end.center.z-p.center.z)*dz)/(l*l),0.f,1.f);
 float gap=std::hypot(end.center.x-p.center.x-u*dx,end.center.z-p.center.z-u*dz)*Terrain::scale;
 if(gap>2.f||std::abs(y-r.heights[i-1]-u*(r.heights[i]-r.heights[i-1]))>.65f)continue;
 float d=(p.distance+u*(q.distance-p.distance))*Terrain::scale;
 for(int dir:{-1,1}){if((dir>0?trafficLength(r)-d:d)<5.f)continue;
 float alignment=(dx*std::sin(a.vehicle.motion.heading)+dz*std::cos(a.vehicle.motion.heading))*dir/l;
 if(alignment<-.25f)continue;float score=alignment-gap*.1f;
 if(score>best.score)best={k,d,dir,score};}
 }}return best;
}
inline bool trafficTransfer(TrafficAgent& a,const std::vector<RoadSurface>& roads,const std::vector<TrafficAgent>& agents){
 if(!a.finished)return false;auto c=trafficConnection(a,roads);if(c.score<=-2)return false;
 TrafficAgent next=a;next.road=c.road;next.distance=c.distance;next.direction=c.direction;next.finished=false;trafficPose(next,roads[c.road]);
 for(const auto& b:agents)if(&b!=&a&&std::abs(b.vehicle.height-next.vehicle.height)<2.f&&std::hypot(b.vehicle.motion.x-next.vehicle.motion.x,b.vehicle.motion.z-next.vehicle.motion.z)<(b.vehicle.design.length+next.vehicle.design.length)*.5f+2.f)return false;
 next.endpointWait=0; a=next;return true;
}

// Wait at blocked connections; reverse only at a genuine dead end with a free lane.
inline bool trafficRecover(TrafficAgent& a,const std::vector<RoadSurface>& roads,const std::vector<TrafficAgent>& agents,float dt){
 if(!a.finished||a.road>=roads.size())return false;
 if(trafficTransfer(a,roads,agents))return true;
 if(trafficConnection(a,roads).score>-2){a.endpointWait=0;return false;}
 a.endpointWait+=std::clamp(dt,0.f,.1f);
 const auto& r=roads[a.road];
 if(a.endpointWait<3.f||trafficLength(r)<10.f)return false;
 TrafficAgent next=a;next.direction=-a.direction;next.finished=false;next.endpointWait=0;
 next.distance=std::clamp(a.distance+next.direction*3.f,0.f,trafficLength(r));
 trafficPose(next,r);
 for(const auto& b:agents)if(&b!=&a&&std::abs(b.vehicle.height-next.vehicle.height)<2.f&&std::hypot(b.vehicle.motion.x-next.vehicle.motion.x,b.vehicle.motion.z-next.vehicle.motion.z)<(b.vehicle.design.length+next.vehicle.design.length)*.5f+3.f)return false;
 a=next;return true;
}

}
