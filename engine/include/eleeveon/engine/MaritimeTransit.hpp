#pragma once
#include "Terrain.hpp"
#include "WaterPhysics.hpp"
#include <array>
namespace eleeveon::engine {
enum class VesselKind { Canoe, Motorboat, Ferry, Cargo, Tug, Yacht, Rescue, Cruise };
struct VesselSpec { float length,width,draft,speed; };
inline constexpr std::array<VesselSpec,8> vesselSpecs{{{5,1.2f,.25f,2},{7,2,.5f,6},{18,6,1.2f,4},{32,9,2,3},{9,3,1,4},{12,4,1,5},{8,3,.6f,7},{36,10,2,3}}};
struct TransitPose { Point2 p; float heading; bool stopped; };
// Path coordinates in atlas units; speed in scene metres/second. Ping-pong with terminal dwell.
inline TransitPose transitPose(const std::vector<Point2>& path,float seconds,float speed,float dwell=4){
 if(path.empty())return {{},0,true}; if(path.size()==1||speed<=0)return {path.front(),0,true};
 float length=0;for(size_t i=1;i<path.size();++i)length+=std::hypot(path[i].x-path[i-1].x,path[i].z-path[i-1].z)*Terrain::scale;
 if(length<=0)return {path.front(),0,true}; dwell=std::max(0.f,dwell);float run=length/speed,half=run+dwell,phase=std::fmod(std::max(0.f,seconds),2*half);bool reverse=phase>=half;float t=phase-(reverse?half:0);bool stopped=t<dwell;float distance=std::clamp((t-dwell)*speed,0.f,length);if(reverse)distance=length-distance;
 for(size_t i=1;i<path.size();++i){auto a=path[i-1],b=path[i];float seg=std::hypot(b.x-a.x,b.z-a.z)*Terrain::scale;if(seg<=0)continue;if(distance<=seg||i+1==path.size()){float f=std::clamp(distance/seg,0.f,1.f);return {{a.x+(b.x-a.x)*f,a.z+(b.z-a.z)*f},std::atan2(b.x-a.x,b.z-a.z)+(reverse?3.14159265f:0),stopped};}distance-=seg;}return {path.back(),0,true};
}
inline const std::vector<Point2> subwayPath{{15340,15050},{17561.391,15260},{19582.827,15270},{21430,15040}};
inline const std::vector<Point2> ancientPath{{15200,14400},{16941.918,14550},{18246.073,14700},{20039.282,14500},{21250,14300}};
inline const std::vector<Point2> shippingPath{{17430.977,15600},{18409.091,16000},{20365.318,16200},{21200,16700}};
inline const std::vector<Point2> resortFerryPath{{15850,16500},{18100,19000},{18500,21380}};
inline constexpr float resortDwell=12.f;
inline TransitPose resortFerryPose(float seconds){return transitPose(resortFerryPath,seconds+38.f,vesselSpecs[2].speed,resortDwell);}
inline const std::array<Point2,2> resortLanding{{{15500,16500},{18500,21700}}};
inline int ferryTerminal(TransitPose pose){if(!pose.stopped)return -1;return std::hypot(pose.p.x-resortFerryPath.front().x,pose.p.z-resortFerryPath.front().z)<1.f?0:1;}
inline bool ferryBoardable(Point2 p,TransitPose pose){int i=ferryTerminal(pose);return i>=0&&std::hypot(p.x-resortLanding[i].x,p.z-resortLanding[i].z)*Terrain::scale<=8.f;}
inline float resortTravelSeconds(){float length=0;for(size_t i=1;i<resortFerryPath.size();++i)length+=std::hypot(resortFerryPath[i].x-resortFerryPath[i-1].x,resortFerryPath[i].z-resortFerryPath[i-1].z)*Terrain::scale;return length/vesselSpecs[2].speed;}
struct FerryArrival { float seconds; bool docked; };
inline FerryArrival ferryArrival(float seconds,int terminal){
 float half=resortTravelSeconds()+resortDwell, cycle=2*half;
 float phase=std::fmod(std::max(0.f,seconds+38.f),cycle);
 float local=std::fmod(phase+(terminal==1?half:0.f),cycle);
 return local<resortDwell?FerryArrival{resortDwell-local,true}:FerryArrival{cycle-local,false};
}
inline int nearbyFerryTerminal(Point2 p,float radius=30.f){for(int i=0;i<2;++i)if(std::hypot(p.x-resortLanding[i].x,p.z-resortLanding[i].z)*Terrain::scale<=radius)return i;return -1;}
struct FerryDock { Point2 shore, berth; float length, heading; };
inline FerryDock ferryDock(int terminal){auto a=resortLanding[terminal==1?1:0];auto b=terminal==1?resortFerryPath.back():resortFerryPath.front();float dx=b.x-a.x,dz=b.z-a.z;return {a,b,std::hypot(dx,dz)*Terrain::scale,std::atan2(dx,dz)};}
inline float dockWalkLength(FerryDock d){return std::max(2.f,d.length-9.f);}
inline float dockDeckHeight(float shoreHeight){return std::max(shoreHeight+.15f,seaLevel+.8f);}
inline bool dockContains(FerryDock d,Point2 p){float x=(p.x-d.shore.x)*Terrain::scale,z=(p.z-d.shore.z)*Terrain::scale;float along=x*std::sin(d.heading)+z*std::cos(d.heading),side=x*std::cos(d.heading)-z*std::sin(d.heading);return along>=-.1f&&along<=dockWalkLength(d)&&std::abs(side)<=2.f;}
inline bool onFerryDock(Point2 p){return dockContains(ferryDock(0),p)||dockContains(ferryDock(1),p);}
inline Point2 dockEnd(int i){auto d=ferryDock(i);float l=(dockWalkLength(d)-1.f)/Terrain::scale;return {d.shore.x+std::sin(d.heading)*l,d.shore.z+std::cos(d.heading)*l};}
inline bool ferryBoardAtPier(Point2 p,TransitPose pose){int i=ferryTerminal(pose);if(i<0)return false;auto q=dockEnd(i);return dockContains(ferryDock(i),p)&&std::hypot(p.x-q.x,p.z-q.z)*Terrain::scale<=3.f;}
// Rails protect the long sides, leaving both ends open for shore access.
inline bool dockRailBlocks(FerryDock d,Point2 a,Point2 b,float feet,float deck){
 if(feet<deck-.4f||feet>deck+1.1f)return false;
 auto local=[&](Point2 p){float x=(p.x-d.shore.x)*Terrain::scale,z=(p.z-d.shore.z)*Terrain::scale;return Point2{x*std::cos(d.heading)-z*std::sin(d.heading),x*std::sin(d.heading)+z*std::cos(d.heading)};};
 auto u=local(a),v=local(b);for(float edge:{-1.7f,1.7f}){if((u.x-edge)*(v.x-edge)>0||std::abs(v.x-u.x)<.00001f)continue;float t=(edge-u.x)/(v.x-u.x),z=u.z+t*(v.z-u.z);if(z>=.5f&&z<=dockWalkLength(d)-.5f)return true;}return false;
}
// Gangway joins the pier to the nearest hull boundary while berthed.
struct Gangway {Point2 start,end; float length;};
inline Gangway ferryGangway(int terminal,TransitPose pose){auto d=ferryDock(terminal);float fx=std::sin(d.heading),fz=std::cos(d.heading);float along=dockWalkLength(d);Point2 a{d.shore.x+fx*along/Terrain::scale,d.shore.z+fz*along/Terrain::scale};float relative=d.heading-pose.heading;float reach=std::min(8.f/std::max(.001f,std::abs(std::cos(relative))),2.6f/std::max(.001f,std::abs(std::sin(relative))));float length=std::max(.1f,d.length-along-reach);return {a,{a.x+fx*length/Terrain::scale,a.z+fz*length/Terrain::scale},length};}
inline float gangwayFraction(Gangway g,Point2 p){float dx=g.end.x-g.start.x,dz=g.end.z-g.start.z;return ((p.x-g.start.x)*dx+(p.z-g.start.z)*dz)/(dx*dx+dz*dz);}
inline bool gangwayContains(Gangway g,Point2 p){float t=gangwayFraction(g,p);return t>=0&&t<=1&&std::hypot(p.x-g.start.x-t*(g.end.x-g.start.x),p.z-g.start.z-t*(g.end.z-g.start.z))*Terrain::scale<=.8f;}
inline float vesselHeave(float seconds,float phase){return .12f*std::sin(seconds*1.8f+phase);}
}
