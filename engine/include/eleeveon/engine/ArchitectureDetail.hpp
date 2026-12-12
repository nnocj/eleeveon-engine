#pragma once
#include "ArchitectureCatalog.hpp"
namespace eleeveon::architecture {
enum class PartKind { Wall, Roof, Window, Door, Trim, Balcony, Canopy, Railing };
struct Point { float x,y,z; };
struct Triangle { Point a,b,c; PartKind kind; modular::Color color; };
struct DetailStyle { modular::Color wall{220,211,190,255}, roof{100,75,65,255}, glass{75,130,155,255}, trim{235,235,225,255}, door{105,75,50,255}; float windowSpacing=3, roofRise=1.2f; bool balconies=true, canopies=true, frames=true, railings=true; };
inline std::vector<Triangle> detailMesh(const Archetype& a,const modular::Properties& p,const DetailStyle& s={}) {
 if(!std::isfinite(s.windowSpacing)||s.windowSpacing<1||!std::isfinite(s.roofRise)||s.roofRise<0||s.roofRise>20||p.width>500||p.depth>500||p.height>500||p.floors<1||p.floors>150)throw std::invalid_argument("invalid detail parameters");
 std::vector<Triangle> out;
 auto vv=volumes(a,p.width,p.depth,p.height);
 for(const auto& v:vv){
 float rad=v.yaw*0.01745329252f,c=std::cos(rad),sn=std::sin(rad),w=v.width/2,d=v.depth/2,h=v.height;
 auto point=[&](float x,float y,float z){return Point{v.x+x*c+z*sn,y,v.z-x*sn+z*c};};
 auto tri=[&](Point a,Point b,Point c,PartKind k,modular::Color col){out.push_back({a,b,c,k,col});};
 auto quad=[&](Point a,Point b,Point c,Point d,PartKind k,modular::Color col){tri(a,b,c,k,col);tri(a,c,d,k,col);};
 auto covered=[&](Point q){for(const auto& other:vv){if(&other==&v)continue;float r=other.yaw*.01745329252f,dx=q.x-other.x,dz=q.z-other.z;float x=dx*std::cos(r)-dz*std::sin(r),z=dx*std::sin(r)+dz*std::cos(r);if(std::abs(x)<other.width*.5f-.0001f&&std::abs(z)<other.depth*.5f-.0001f&&q.y<other.height-.0001f)return true;}return false;};
 auto face=[&](float x1,float z1,float x2,float z2,bool front){
 
 float dx=x2-x1,dz=z2-z1,len=std::hypot(dx,dz),nx=-dz/len*.025f,nz=dx/len*.025f;
 auto f=[&](float t,float y){return point(x1+dx*t+nx,y,z1+dz*t+nz);};
 unsigned floors=std::max(1u,static_cast<unsigned>(std::ceil(p.floors*h/p.height)));float fh=h/floors;unsigned bays=std::max(1u,static_cast<unsigned>(len/s.windowSpacing));
 for(unsigned j=0;j<floors;++j)for(unsigned i=0;i<bays;++i){float left=float(i)/bays,right=float(i+1)/bays, bottom=j*fh,top=(j+1)*fh;bool hidden=true;for(float u:{left,(left+right)*.5f,right})for(float y:{bottom,(bottom+top)*.5f,top})hidden &= covered(f(u,y));if(hidden)continue;
 quad(point(x1+dx*left,bottom,z1+dz*left),point(x1+dx*right,bottom,z1+dz*right),point(x1+dx*right,top,z1+dz*right),point(x1+dx*left,top,z1+dz*left),PartKind::Wall,s.wall);
 float t=(i+.5f)/bays,half=.28f/bays;bool door=front&&j==0&&i==bays/2;float low=j*fh+(door?0:.28f*fh),high=j*fh+.83f*fh;quad(f(t-half,low),f(t+half,low),f(t+half,high),f(t-half,high),door?PartKind::Door:PartKind::Window,door?s.door:s.glass);if(s.frames&&!door){float e=.035f/bays;quad(f(t-half-e,low),f(t-half,low),f(t-half,high),f(t-half-e,high),PartKind::Trim,s.trim);quad(f(t+half,low),f(t+half+e,low),f(t+half+e,high),f(t+half,high),PartKind::Trim,s.trim);}}
 };
 face(-w,-d,-w,d,false);face(-w,d,w,d,true);face(w,d,w,-d,false);face(w,-d,-w,-d,false);
 auto A=point(-w,h,-d),B=point(-w,h,d),C=point(w,h,d),D=point(w,h,-d);float r=std::min(s.roofRise,std::min(w,d));
 if(a.roof==Roof::Flat||r==0)quad(A,B,C,D,PartKind::Roof,s.roof);
 else if(a.roof==Roof::Shed){auto E=point(w,h+r,d),F=point(w,h+r,-d);quad(A,B,E,F,PartKind::Roof,s.roof);quad(D,F,E,C,PartKind::Wall,s.wall);tri(B,C,E,PartKind::Wall,s.wall);tri(A,F,D,PartKind::Wall,s.wall);}
 else {float ridge=a.roof==Roof::Hip?d*.5f:d;auto E=point(0,h+r,-ridge),F=point(0,h+r,ridge);quad(A,B,F,E,PartKind::Roof,s.roof);quad(E,F,C,D,PartKind::Roof,s.roof);tri(B,C,F,a.roof==Roof::Hip?PartKind::Roof:PartKind::Wall,a.roof==Roof::Hip?s.roof:s.wall);tri(A,E,D,a.roof==Roof::Hip?PartKind::Roof:PartKind::Wall,a.roof==Roof::Hip?s.roof:s.wall);}
 if(a.canopy&&s.canopies){float y=std::min(h*.8f,2.8f);quad(point(-w*.5f,y,d),point(-w*.5f,y,d+1),point(w*.5f,y,d+1),point(w*.5f,y,d),PartKind::Canopy,s.trim);}
 if(a.balcony&&s.balconies&&h>5){float y=h*.5f,b=w*.6f;quad(point(-b,y,d),point(-b,y,d+1),point(b,y,d+1),point(b,y,d),PartKind::Balcony,s.trim);
 if(s.railings){auto rail=[&](float x,float z,float xx,float zz){quad(point(x,y+.94f,z),point(xx,y+.94f,zz),point(xx,y+1.02f,zz),point(x,y+1.02f,z),PartKind::Railing,s.trim);};rail(-b,d+1,b,d+1);rail(-b,d,-b,d+1);rail(b,d,b,d+1);unsigned count=std::max(1u,static_cast<unsigned>(std::ceil(2*b/.15f)));for(unsigned i=0;i<=count;++i){float x=-b+2*b*i/count;quad(point(x-.018f,y,d+1),point(x+.018f,y,d+1),point(x+.018f,y+1,d+1),point(x-.018f,y+1,d+1),PartKind::Railing,s.trim);}}}
 }return out;
}
}
