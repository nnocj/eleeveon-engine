#pragma once
#include "MaritimeTransit.hpp"
namespace eleeveon::engine {
struct UndergroundWalk {
 int route=-1; float distance=0, lateral=0;
 float yaw=0,pitch=0;
 void look(float turn,float tilt){yaw=std::remainder(yaw+turn,6.2831853f);pitch=std::clamp(pitch+tilt,-1.4f,1.4f);}
 void move(float forward,float side,float dt,bool run){float f=forward*std::cos(yaw)-side*std::sin(yaw), x=forward*std::sin(yaw)+side*std::cos(yaw);float n=std::max(1.f,std::hypot(f,x));distance=std::clamp(distance+f/n*(run?8.f:4.f)*dt,0.f,length());lateral=std::clamp(lateral+x/n*(run?8.f:4.f)*dt,-5.5f,5.5f);}
 bool active()const{return route>=0;}
 const std::vector<Point2>& path()const{return route==1?ancientPath:subwayPath;}
 float length()const{float n=0;auto& p=path();for(size_t i=1;i<p.size();++i)n+=std::hypot(p[i].x-p[i-1].x,p[i].z-p[i-1].z)*Terrain::scale;return n;}
 void enter(int r,bool end){route=r;distance=end?length():0;lateral=0;yaw=end?3.14159265f:0.f;pitch=0;}
 void step(float forward,float side,float dt){distance=std::clamp(distance+forward*4.f*dt,0.f,length());lateral=std::clamp(lateral+side*3.f*dt,-2.f,2.f);}
 int exitEnd()const{return distance<=3?0:distance>=length()-3?1:-1;}
 Point2 position()const{float d=distance;auto& p=path();for(size_t i=1;i<p.size();++i){float n=std::hypot(p[i].x-p[i-1].x,p[i].z-p[i-1].z)*Terrain::scale;if(n<=0)continue;if(d<=n){float t=d/n;return {p[i-1].x+(p[i].x-p[i-1].x)*t,p[i-1].z+(p[i].z-p[i-1].z)*t};}d-=n;}return p.back();}
};
}
