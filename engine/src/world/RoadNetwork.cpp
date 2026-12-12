#include "labadi/RoadNetwork.hpp"
#include "labadi/Physics.hpp"
#include <algorithm>
#include <cmath>
namespace labadi::roads {
float widthFor(const std::string& k){return k=="road_tunnel"?160.f:k=="motorway"?240.f:k=="bridge"?180.f:k=="dual"?180.f:k=="interchange"?110.f:k=="arterial"?160.f:k=="gravel"?70.f:90.f;}
std::vector<Vec2> roundedPath(const std::vector<Vec2>& a,int subdivisions){
 if(a.size()<3)return a;
 subdivisions=std::clamp(subdivisions,1,16);
 std::vector<Vec2> out;out.reserve(a.size()*(subdivisions+2));out.push_back(a.front());
 for(size_t i=1;i+1<a.size();++i){
  Vec2 prev=a[i-1],center=a[i],next=a[i+1];
  const float lenA=distance(prev,center),lenB=distance(center,next);
  if(lenA<1||lenB<1){out.push_back(center);continue;}
  // Curvature is restricted to the corner so junction/road endpoints remain fixed.
  float trim=std::min({70.f,lenA*.22f,lenB*.22f});
  Vec2 start{center.x+(prev.x-center.x)*trim/lenA,center.y+(prev.y-center.y)*trim/lenA};
  Vec2 end{center.x+(next.x-center.x)*trim/lenB,center.y+(next.y-center.y)*trim/lenB};
  out.push_back(start);
  for(int k=1;k<subdivisions;k++){
   float t=float(k)/subdivisions,u=1.f-t;
   out.push_back({u*u*start.x+2*u*t*center.x+t*t*end.x,u*u*start.y+2*u*t*center.y+t*t*end.y});
  }
  out.push_back(end);
 }
 out.push_back(a.back());return out;
}
float distanceToRoad(Vec2 p,const Road&r){
 float best=1e9f;for(size_t i=1;i<r.path.size();i++)best=std::min(best,physics::pointSegmentDistance(p,r.path[i-1],r.path[i]));return best;
}
bool pathNearBox(const Road&r,Vec2 p,float hx,float hy,float clearance){
 // Conservative footprint test: no building is placed with its rectangle on the roadway.
 float reach=std::hypot(hx,hy)+clearance+widthFor(r.kind)*.5f;
 return distanceToRoad(p,r)<reach;
}
Diagnostics diagnose(const std::vector<Road>& rs,float tol){
 Diagnostics d;d.roads=int(rs.size());
 for(size_t i=0;i<rs.size();++i){const auto& r=rs[i];if(r.path.size()<2||r.kind=="rail_tunnel")continue;
  for(Vec2 endpoint:{r.path.front(),r.path.back()}){
   bool connected=false;
   for(size_t j=0;j<rs.size()&&!connected;++j){if(j==i||rs[j].kind=="rail_tunnel")continue;
    const auto&other=rs[j];
    // Bridges/ramp mouths can connect to road surfaces of different elevations,
    // but crossing grade-separated roads mid-span does not create a junction.
    if(r.level!=other.level && r.kind!="bridge"&&other.kind!="bridge"&&r.kind!="interchange"&&other.kind!="interchange")continue;
    if(distanceToRoad(endpoint,other)<tol)connected=true;
   }
   if(connected)d.connectedEnds++;else d.isolatedEnds++;
  }
 }
 return d;
}
}
