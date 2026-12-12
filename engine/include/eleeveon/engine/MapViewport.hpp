#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
struct MapPoint { float x=0,y=0; };
inline float mapWrapDegrees(float a){if(!std::isfinite(a))return 0;float v=std::fmod(a,360.f);return v<0?v+360.f:v;}
inline float mapAngleDelta(float from,float to){return std::remainder(to-from,360.f);}
inline MapPoint mapRotate(MapPoint p,float degrees){float a=degrees*.017453292519943295f,c=std::cos(a),s=std::sin(a);return {p.x*c-p.y*s,p.x*s+p.y*c};}
struct MapTwist {
 bool tracking=false;int first=-1,second=-1;float last=0,lastDistance=0,zoomRatio=1;
 void clear(){tracking=false;first=second=-1;zoomRatio=1;lastDistance=0;}
 float step(int a,int b,MapPoint p,MapPoint q){
  if(a==b||std::hypot(q.x-p.x,q.y-p.y)<12.f){clear();return 0;}
  if(tracking&&a==second&&b==first){std::swap(a,b);std::swap(p,q);}
  float angle=std::atan2(q.y-p.y,q.x-p.x)*57.295779513f;
  float distance=std::hypot(q.x-p.x,q.y-p.y);bool same=tracking&&a==first&&b==second;
  float delta=same?mapAngleDelta(last,angle):0.f;zoomRatio=same&&lastDistance>0?std::clamp(distance/lastDistance,.5f,2.f):1.f;lastDistance=distance;
  first=a;second=b;last=angle;tracking=true;return delta;
 }
};
struct MapViewport {
 static constexpr float minZoom=.75f,maxZoom=160.f;
 int labelDensity=1;
 float x=0,y=0,zoom=1,markerX=0,markerY=0,rotation=0; bool underground=false; bool initialized=false,marked=false;
 void reset(float w,float h){x=w/2;y=h/2;zoom=1;rotation=0;initialized=true;}
 void setRotation(float angle){rotation=mapWrapDegrees(angle);}
 void rotate(float delta){setRotation(rotation+delta);}
 float scale(float panelWidth,float panelHeight,float w,float h)const{return std::max(.000001f,std::min((panelWidth-24)/w,(panelHeight-24)/h)*zoom);}
 MapPoint screenOffsetToWorld(float dx,float dy,float scale)const{if(scale<=0)return {x,y};auto p=mapRotate({dx/scale,dy/scale},-rotation);return {x+p.x,y+p.y};}
 MapPoint worldToScreenOffset(float wx,float wy,float scale)const{auto p=mapRotate({wx-x,wy-y},rotation);return {p.x*scale,p.y*scale};}
 MapPoint visibleHalfExtents(float panelWidth,float panelHeight,float scale)const{
  if(scale<=0)return {};
  auto axis=mapRotate({1,0},rotation);float c=std::abs(axis.x),s=std::abs(axis.y);
  return {(panelWidth*c+panelHeight*s)/(2*scale),(panelWidth*s+panelHeight*c)/(2*scale)};
 }
 void pan(float dx,float dy,float scale,float w,float h){if(scale<=0)return;auto p=screenOffsetToWorld(-dx,-dy,scale);x=std::clamp(p.x,0.f,w);y=std::clamp(p.y,0.f,h);}
 void scroll(float steps){zoom=std::clamp(zoom*std::pow(1.2f,steps),minZoom,maxZoom);}
 void scrollAt(float steps,float dx,float dy,float panelWidth,float panelHeight,float w,float h){
  if(steps==0)return;auto before=screenOffsetToWorld(dx,dy,scale(panelWidth,panelHeight,w,h));scroll(steps);auto after=screenOffsetToWorld(dx,dy,scale(panelWidth,panelHeight,w,h));x=std::clamp(x+before.x-after.x,0.f,w);y=std::clamp(y+before.y-after.y,0.f,h);
 }
 void mark(float px,float py,float w,float h){markerX=std::clamp(px,0.f,w);markerY=std::clamp(py,0.f,h);marked=true;}
};
}
