#pragma once
#include "IntercontinentalPresentation.hpp"
#include "GlobalMapChart.hpp"
namespace eleeveon::engine::planet {
// The airborne minimap uses a single geographic projection for terrain,
// airport geometry and GPS tracks. The surface is the same one used by flight.
struct RegionalFlightMap {
 static constexpr int columns=16,rows=12;
 static double metresAcross(double coverage){return 8000.*std::max(.1,coverage);}
 static Geo sample(Geo centre,double x,double y,double rotation){
  double c=std::cos(rotation),s=std::sin(rotation);
  double east=x*c+y*s,south=-x*s+y*c;
  return aviation_global::advance(centre,std::atan2(east,-south),std::hypot(east,south));
 }
 static std::array<double,2> project(Geo centre,Geo point,double rotation){
  double d=global::distance(centre,point),angle=chart::bearing(centre,point)*deg+rotation;
  return {d*std::sin(angle),-d*std::cos(angle)};
 }
 bool ready=false;Geo centre{};double rotation=0,width=0,height=0;
 std::array<GeographyRGB,columns*rows> cells{};
 bool update(Geo g,double r,double w,double h){
  if(ready&&std::abs(w-width)<.01&&std::abs(h-height)<.01&&global::distance(g,centre)<w/columns*.20&&std::abs(std::remainder(r-rotation,2*pi))<.04)return false;
  centre=g;rotation=r;width=w;height=h;
  for(int j=0;j<rows;++j)for(int i=0;i<columns;++i){auto p=sample(g,((i+.5)/columns-.5)*w,((j+.5)/rows-.5)*h,r);cells[j*columns+i]=geographyColour(geography(p));}
  ready=true;return true;
 }
};
}
