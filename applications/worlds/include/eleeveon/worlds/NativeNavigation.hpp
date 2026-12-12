#pragma once
#include "eleeveon/worlds/NativeJourney.hpp"
namespace eleeveon::worlds::native {
// Equirectangular global map; positions are geographic, never atlas pixels.
inline math::Vec3 mapPoint(p::Geo g,ui::Rect r){return {r.x+(g.lon+p::pi)/(2*p::pi)*r.w,r.y+(p::pi/2-g.lat)/p::pi*r.h,0};}
inline int airportAt(ui::Rect r,double x,double y,double radius=16){int result=-1;double best=radius;auto ports=p::aviation_global::airports();for(int i=0;i<int(ports.size());++i){auto a=mapPoint(ports[i].location,r);double d=std::hypot(x-a.x,y-a.y);if(d<best){best=d;result=i;}}return result;}
// Sample a great-circle route and split at the antimeridian at rendering time.
inline std::vector<p::Geo> directRoute(p::Geo from,p::Geo to){auto a=engine::global::unit(from),b=engine::global::unit(to);double theta=std::acos(std::clamp(p::dot(a,b),-1.,1.));std::vector<p::Geo> route;route.reserve(65);if(theta<1e-10)return {from,to};auto tangent=b-a*p::dot(a,b);if(p::norm(tangent)<1e-10){auto reference=std::abs(a.y)<.9?p::Vec{0,1,0}:p::Vec{1,0,0};tangent=reference-a*p::dot(a,reference);}tangent=tangent*(1/p::norm(tangent));for(int i=0;i<=64;i++){double t=theta*i/64;auto v=a*std::cos(t)+tangent*std::sin(t);route.push_back(p::geographic(p::Planet{},v*p::Planet{}.radius));}return route;}
struct SearchResult {std::string label;int index;bool airport;};
std::vector<SearchResult> searchDestinations(const Journey&,std::string_view query);
// Normalized drag position survives window resizing. Input consumption is confined
// to the map and its toolbar; no simulation controls are swallowed elsewhere.
struct MiniMapView {
 double u=1,v=.25,zoom=1,grabX=0,grabY=0;bool headingUp=false,dragging=false;unsigned contact=0;
 mutable bool sampled=false;
 mutable double sampleLat=0,sampleLon=0,sampleAngle=0,sampleSpan=0;
 mutable std::array<graphics::Color,16*16> colours{};
 mutable unsigned refreshes=0;
 ui::Rect rect(int w,int h)const;
 bool handle(const platform::WindowEvent&,int w,int h);
};
void drawJourneyMiniMap(const Journey&,const MiniMapView&,graphics::DrawList&,int w,int h);
void drawNavigationMap(const Journey&,graphics::DrawList&,ui::Rect,int w,int h);
}
