#pragma once
#include "Terrain.hpp"
namespace eleeveon::engine {
struct RoadSection { Point2 center, normal; float distance; };
inline std::vector<RoadSection> roadSections(const std::vector<Point2>& path,float spacing=30){
 std::vector<RoadSection> out; float distance=0; spacing=std::max(1.f,spacing);
 for(size_t i=1;i<path.size();++i){auto a=path[i-1],b=path[i];float dx=b.x-a.x,dz=b.z-a.z,l=std::hypot(dx,dz);if(l<.001f)continue;
 int n=std::max(1,int(std::ceil(l/spacing))); Point2 normal{-dz/l,dx/l};
 if(!out.empty()){auto& last=out.back();float nx=last.normal.x+normal.x,nz=last.normal.z+normal.z;float len=std::hypot(nx,nz);if(len>.01f){nx/=len;nz/=len;float dot=std::max(.5f,nx*normal.x+nz*normal.z);last.normal={nx/dot,nz/dot};}}
 else out.push_back({a,normal,distance});
 for(int j=1;j<=n;++j){float u=float(j)/n;out.push_back({{a.x+dx*u,a.z+dz*u},normal,distance+l*u});}distance+=l;
 }return out;
}
inline Point2 roadEdge(const RoadSection& s,float offset){return {s.center.x+s.normal.x*offset,s.center.z+s.normal.z*offset};}
}
