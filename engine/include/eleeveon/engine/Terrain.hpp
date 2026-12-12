#pragma once
#include <vector>
#include "NaturalRegions.hpp"
#include "FacilityLayout.hpp"
#include "InlandWater.hpp"
#include <functional>
#include <utility>
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
struct Point2 { float x=0,z=0; }; // atlas units, not renderer coordinates
struct Point3 { float x=0,y=0,z=0; }; // scene units
using Coast=std::vector<Point2>;
inline float segmentDistance(Point2 p,Point2 a,Point2 b){
 float x=b.x-a.x,z=b.z-a.z,l=x*x+z*z;
 float t=l>0?std::clamp(((p.x-a.x)*x+(p.z-a.z)*z)/l,0.f,1.f):0;
 return std::hypot(p.x-a.x-t*x,p.z-a.z-t*z);
}
inline bool inside(Point2 p,const Coast& c){bool hit=false;for(size_t i=0,j=c.size()?c.size()-1:0;i<c.size();j=i++){
 auto a=c[i],b=c[j];if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)hit=!hit;
 }return hit;}
class Terrain {
 std::vector<Coast> coasts_;
public:
 std::function<float(Point2,float)> adjust;
 static constexpr float scale=.1f;
 explicit Terrain(std::vector<Coast> c):coasts_(std::move(c)){}
 float height(Point2 p)const{float h=naturalHeight(p);return adjust?adjust(p,h):h;}
 float naturalHeight(Point2 p)const{
  if(p.x>=55050&&p.x<=56550&&p.z>=100&&p.z<=56450)return aerospaceRunwayElevation;
  for(const auto& c:coasts_){if(!inside(p,c))continue;float edge=1e9f;
   for(size_t i=0;i<c.size();++i)edge=std::min(edge,segmentDistance(p,c[i],c[(i+1)%c.size()]));
   float t=std::clamp(edge/450.f,0.f,1.f);t=t*t*(3-2*t);
   auto hill=[&](float x,float z,float radius,float h){float dx=(p.x-x)/radius,dz=(p.z-z)/radius;return h*std::exp(-(dx*dx+dz*dz)*2);};
   // Broad foothills, low coastal development plains and one concentrated mountain.
   float h=3+hill(13500,35000,2200,48)+hill(22200,17650,850,10)
       +hill(11900,11000,1250,9)+hill(14300,15900,1100,6)
       +hill(4000,10000,4200,22)
       +hill(13500,35000,4800,48)+hill(23500,35500,5500,38)
       +hill(30000,35000,3000,18);
   if(p.x>40000 || p.z>40000) h+=hill(52000,38000,4200,70)+hill(48000,47000,3900,48)+hill(29000,49000,4500,65)+hill(13000,49000,3500,32)+hill(53000,7000,2200,18);
   // Extension-only ridges and broad valley cuts; preserve legacy terrain exactly.
   float extension=std::clamp(std::max(p.x-40000.f,p.z-40000.f)/1800.f,0.f,1.f);
   extension=extension*extension*(3-2*extension);
   h+=extension*(hill(53700,34000,1900,24)+hill(32000,51000,2200,22)
       -hill(47200,39500,2200,18)-hill(23000,47000,2400,12));
   h=std::max(3.f,h);
   // Keep the runway level, with a smooth transition outside its reserve.
   float runway=std::max(std::abs(p.x-runwayX/scale)/850.f,std::abs(p.z-runwayCenter/scale)/(runwayLength/scale/2+100.f));
   float blend=std::clamp((runway-1.f)/.6f,0.f,1.f);blend=blend*blend*(3-2*blend);
   return riverbed(p.x,p.z,shapeNaturalRegion(t*(3+(h-3)*blend),naturalRegion(p.x,p.z)));
  }return 0;
 }
 Point3 point(Point2 p,float offset=0)const{return {p.x*scale,height(p)+offset,p.z*scale};}
};
}
