#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct MapBox {float x,y,w,h;};
inline bool mapOverlap(MapBox a,MapBox b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
inline bool placeMapLabel(float x,float y,float w,float h,MapBox bounds,const std::vector<MapBox>& occupied,MapBox& result){
 for(auto p: {MapBox{x+8,y-h/2,w,h},MapBox{x-w-8,y-h/2,w,h},MapBox{x-w/2,y-h-8,w,h},MapBox{x-w/2,y+8,w,h}}){
 if(p.x<bounds.x||p.y<bounds.y||p.x+p.w>bounds.x+bounds.w||p.y+p.h>bounds.y+bounds.h)continue;
 if(std::none_of(occupied.begin(),occupied.end(),[&](MapBox b){return mapOverlap(p,b); })){result=p;return true;}}
 return false;
}
inline float mapScaleMeters(float pixels,float zoom){if(!(pixels>0&&zoom>0))return 0;float limit=pixels/zoom/10.f;float base=std::pow(10.f,std::floor(std::log10(limit)));return limit>=5*base?5*base:limit>=2*base?2*base:base;}
}
