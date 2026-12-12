#pragma once
#include "WeatherHazards.hpp"
#include "raylib.h"
#include "RaylibGradientCompat.hpp"
namespace eleeveon::engine::planet::weather {
inline Color color(SkyTone t){return {static_cast<unsigned char>(t.r),static_cast<unsigned char>(t.g),static_cast<unsigned char>(t.b),255};}
inline Color sky(const Snapshot& w){return color(palette(w).horizon);}
inline void drawSky(const Snapshot& w){auto p=palette(w);ClearBackground(color(p.horizon));DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight(),color(p.zenith),color(p.horizon));}
// Bounded screen-projected sky layer, drawn BEFORE terrain and interiors.
// Angular sizes use the real catalogue; a minimum pixel radius aids visibility.
inline void celestialSky(const Snapshot& w,Geo g,double epoch,Camera3D camera){
 auto a=skyfield::at(g,epoch);auto p=palette(w);double eclipse=1-.78*a.obscuration;
 auto tone=[&](SkyTone t){return color({t.r*eclipse,t.g*eclipse,t.b*eclipse});};
 ClearBackground(tone(p.horizon));DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight(),tone(p.zenith),tone(p.horizon));
 Vec forward{camera.target.x-camera.position.x,camera.target.y-camera.position.y,camera.target.z-camera.position.z};forward=skyfield::unit(forward);
 const float focal=GetScreenHeight()*.5f/std::tan(camera.fovy*float(pi/360));
 auto project=[&](Vec direction,Vector2& out){if(dot(direction,forward)<.08)return false;out=GetWorldToScreen({camera.position.x+float(direction.x*1000),camera.position.y+float(direction.y*1000),camera.position.z+float(direction.z*1000)},camera);return std::isfinite(out.x)&&std::isfinite(out.y)&&out.x>-200&&out.x<GetScreenWidth()+200&&out.y>-200&&out.y<GetScreenHeight()+200;};
 auto alpha=[](double v){return static_cast<unsigned char>(std::clamp(v,0.,255.));};
 double darkness=std::clamp((-a.sun.y-.05)/.20,0.,1.)*(1-w.cloud*.85);
 if(darkness>.03)for(unsigned i=0;i<128;++i){auto v=skyfield::star(i,g,epoch);Vector2 q;if(v.y>.01&&project(v,q))DrawCircleV(q,i%11==0?1.6f:.8f,{218,230,250,alpha(210*darkness*(.45+.55*(i%7)/6.))});}
 // Aurora is a stylized, bounded polar-night ribbon; no magnetosphere solver.
 if(a.aurora*darkness>.045){for(int band=0;band<2;++band){Vector2 prev{};bool have=false;for(int i=0;i<=48;++i){double az=(g.lat>=0?0.:pi)-1.4+2.8*i/48.;double el=.22+.07*band+.06*std::sin(i*.27+epoch/180.);Vec v{std::sin(az)*std::cos(el),std::sin(el),-std::cos(az)*std::cos(el)};Vector2 q;bool ok=project(v,q);if(ok&&have&&std::abs(q.x-prev.x)<200){for(int k=0;k<4;++k)DrawLineEx({prev.x,prev.y-k*5},{q.x,q.y-k*5},7,{80,alpha(210-15*band),alpha(145+45*band),alpha(95*a.aurora*darkness*(1-k*.20))});}prev=q;have=ok;}}}
 Vector2 sun{},moon{};bool sv=a.sun.y>-.015&&project(a.sun,sun),mv=a.moon.y>-.015&&project(a.moon,moon);
 float sr=std::max(1.4f,focal*float(std::tan(a.sunRadius))),mr=std::max(1.4f,focal*float(std::tan(a.moonRadius)));
 if(sv){::eleeveon::engine::raylib_compat::circleGradient(sun,sr*5,{255,216,125,alpha(70*(1-w.cloud))},{255,216,125,0});DrawCircleV(sun,sr,{255,237,174,255});}
 if(mv){if(a.obscuration>0)DrawCircleV(moon,mr,{24,28,38,255});else if(a.illumination>.015){
  // Project the sunlit side of the moon towards Hunu, with a curved terminator.
  Vec tangent=a.sun-a.moon*dot(a.sun,a.moon);Vector2 lit{};bool litOk=norm(tangent)>1e-6&&project(skyfield::unit(a.moon+tangent*(.02/norm(tangent))),lit);float dx=litOk?lit.x-moon.x:1.f,dy=litOk?lit.y-moon.y:0.f;float len=std::hypot(dx,dy);if(len<.01f){dx=1;dy=0;len=1;}dx/=len;dy/=len;double phase=2*a.illumination-1;
  for(int j=0;j<24;++j){float y=mr*(-1.f+2.f*(j+.5f)/24.f),r=std::sqrt(std::max(0.f,mr*mr-y*y));float start=float(-phase*r);DrawLineEx({moon.x+dx*start-dy*y,moon.y+dy*start+dx*y},{moon.x+dx*r-dy*y,moon.y+dy*r+dx*y},std::max(.7f,2*mr/24),{214,221,224,alpha(220*(1-.45*w.cloud))});}
 }}
 // Low-cost drifting cloud silhouettes, not volumetric cloud geometry.
 if(w.cloud>.12){for(int i=0;i<22;++i){double az=std::remainder(i*2.399963+g.lon*2+epoch*.000021,2*pi),el=.18+.9*(.5+.5*std::sin(i*4.1+g.lat));Vec v{std::sin(az)*std::cos(el),std::sin(el),-std::cos(az)*std::cos(el)};Vector2 q;if(!project(v,q))continue;float r=focal*(.035f+.02f*(i%4));Color c{alpha(80+145*w.daylight),alpha(86+139*w.daylight),alpha(100+130*w.daylight),alpha(110*w.cloud)};for(int j=0;j<3;++j)DrawCircleV({q.x+(j-1)*r*.8f,q.y+((j==1)?-r*.22f:0)},r*(j==1?1.f:.73f),c);}}
}
inline void particles(const Snapshot& w,double seconds){
 if(w.precipitation<.08)return;int width=GetScreenWidth(),height=GetScreenHeight();if(width<=0||height<=0)return;
 int n=int(100*w.precipitation);bool snow=w.temperature<273.15;double tick=std::fmod(seconds,3600.);for(int i=0;i<n;++i){float x=float(std::fmod(i*139.73+tick*(snow?12.:95.)+width*100000.,width));float y=float(std::fmod(i*77.3+tick*(snow?32.:480.),height));if(y<0)y+=height;if(x<0)x+=width;if(snow)DrawCircle(int(x),int(y),1.8f,{230,240,250,155});else DrawLine(int(x),int(y),int(x-4),int(y-12),{190,214,235,105});}
}
}
