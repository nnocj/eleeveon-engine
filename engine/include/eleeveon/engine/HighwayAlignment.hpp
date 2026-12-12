#pragma once
#include "RegionalConnections.hpp"
namespace eleeveon::engine {
// Gentle quadratic alignment, preserving both network junctions. Reject any
// alternative that introduces water, excessive grade or excessive earthwork.
inline std::vector<Point2> highwayAlignment(const Terrain& terrain,const RegionalConnection& link){
 const auto a=link.a,b=link.b; const float dx=b.x-a.x,dz=b.z-a.z,L=std::hypot(dx,dz);
 if(link.bridge||L<1500)return {a,b};
 std::vector<Point2> best{a,b};float bestScore=1e30f;
 for(float bend:{0.f,.06f,-.06f,.12f,-.12f}){
  std::vector<Point2> path; const int n=std::max(2,int(std::ceil(L/100.f)));
  for(int i=0;i<=n;++i){float u=float(i)/n,v=4*u*(1-u)*bend;path.push_back({a.x+u*dx-v*dz,a.z+u*dz+v*dx});}
  path.front()=a;path.back()=b;
  float score=0;bool safe=true;
  for(int i=1;i<=n&&safe;++i){auto p=path[i-1],q=path[i];float step=std::hypot(q.x-p.x,q.z-p.z)*Terrain::scale/4;float last=terrain.naturalHeight(p);
   for(int j=1;j<=4;++j){float u=j/4.f;Point2 c{p.x+(q.x-p.x)*u,p.z+(q.z-p.z)*u};float h=terrain.naturalHeight(c),grade=std::abs(h-last)/step; if(h<2||grade>.08001f){safe=false;break;}score+=step*(1+100*grade*grade);last=h;}
  }
  if(safe&&score<bestScore){bestScore=score;best=std::move(path);}
 }
 return best;
}
}
