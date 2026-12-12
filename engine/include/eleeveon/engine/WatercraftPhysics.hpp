#include "eleeveon/engine/RegionalPlan.hpp"
#pragma once
#include "WaterPhysics.hpp"
#include "MaritimeTransit.hpp"
#include "InlandWater.hpp"
namespace eleeveon::engine {
struct WatercraftState { Point2 position{}; float heading=0,speed=0; };
struct WatercraftInput { float throttle=0,steering=0; };
// Positions are atlas units; speed and acceleration are metres/second.
inline bool vesselClear(Point2 p,float radius,const std::vector<Coast>& coasts){
 if(!openWater(p,coasts))return false;
 float r=radius/Terrain::scale;
 if(p.x<r||p.z<r||p.x>region::sideAtlasUnits()-r||p.z>region::sideAtlasUnits()-r)return false;
 for(const auto& c:coasts)for(size_t i=0;i<c.size();++i)if(segmentDistance(p,c[i],c[(i+1)%c.size()])<r)return false;
 return true;
}
inline bool navigableWater(Point2 p,VesselSpec spec,const std::vector<Coast>& coasts){
 float radius=.5f*std::hypot(spec.length,spec.width);
 if(vesselClear(p,radius,coasts))return true;
 float r=radius/Terrain::scale;
 if(inlandWater(p.x,p.z).depth<spec.draft+.2f)return false;
 for(int i=0;i<16;++i){float a=i*6.2831853f/16; if(inlandWater(p.x+r*std::cos(a),p.z+r*std::sin(a)).depth<spec.draft+.2f)return false;}
 return true;
}
inline float vesselSurface(Point2 p,float time){auto w=inlandWater(p.x,p.z);return w.depth>0?w.surface+.025f*std::sin(time*2+p.z*.03f):seaLevel+waterWave(p.x*Terrain::scale,p.z*Terrain::scale,time);}
inline void stepWatercraft(WatercraftState& s,WatercraftInput input,VesselKind kind,float dt,float time,const std::vector<Coast>& coasts){
 if(!std::isfinite(dt)||dt<=0||!std::isfinite(input.throttle)||!std::isfinite(input.steering)||!std::isfinite(time)||!std::isfinite(s.speed)||!std::isfinite(s.heading))return;
 auto spec=vesselSpecs.at(static_cast<size_t>(kind));
 float radius=.5f*std::hypot(spec.length,spec.width);
 if(!navigableWater(s.position,spec,coasts)){s.speed=0;return;}
 dt=std::min(dt,.25f);int n=std::max(1,int(std::ceil(dt/.02f)));float h=dt/n;
 for(int i=0;i<n;++i){float target=std::clamp(input.throttle,-.35f,1.f)*spec.speed;
 s.speed+=std::clamp(target-s.speed,-2.f*h,1.5f*h);
 s.heading=std::remainder(s.heading+std::clamp(input.steering,-1.f,1.f)*std::clamp(s.speed/spec.speed,-1.f,1.f)*.85f*h,6.2831853f);
 auto w=inlandWater(s.position.x,s.position.z);auto c=w.depth>0?Point2{w.currentX,w.currentZ}:coastalCurrent(s.position,time+i*h);Point2 q{s.position.x+(std::sin(s.heading)*s.speed+c.x)*h/Terrain::scale,s.position.z+(std::cos(s.heading)*s.speed+c.z)*h/Terrain::scale};
 if(navigableWater(q,spec,coasts))s.position=q;else{s.speed=0;break;}
 }
}
}
