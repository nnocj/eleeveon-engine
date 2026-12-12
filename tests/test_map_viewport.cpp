#include "eleeveon/engine/MapViewport.hpp"
#include <cassert>
using namespace eleeveon::engine;
static bool near(float a,float b){return std::abs(a-b)<.002f;}
int main(){
 MapViewport m;m.reset(100,200);assert(m.x==50&&m.y==100);m.pan(10,-20,2,100,200);assert(m.x==45&&m.y==110);m.scroll(100);assert(m.zoom==MapViewport::maxZoom);m.scroll(-100);assert(m.zoom==.75f);m.mark(-10,300,100,200);assert(m.marked&&m.markerX==0&&m.markerY==200);m.pan(1000,1000,1,100,200);assert(m.x==0&&m.y==0);
 m.reset(1000,2000);m.setRotation(90);m.pan(40,0,2,1000,2000);assert(near(m.x,500)&&near(m.y,1020));
 // Panning is in screen coordinates, including non-cardinal orientations.
 for(float a:{0.f,45.f,90.f,137.f,180.f,270.f,359.f}){
  m.reset(1000,2000);m.setRotation(a);float scale=2.5f;
  auto before=m.worldToScreenOffset(520,1015,scale);m.pan(23,-17,scale,1000,2000);auto after=m.worldToScreenOffset(520,1015,scale);assert(near(after.x-before.x,23)&&near(after.y-before.y,-17));
  auto p=m.screenOffsetToWorld(50,-70,scale);auto q=m.worldToScreenOffset(p.x,p.y,scale);assert(near(q.x,50)&&near(q.y,-70));
  m.mark(p.x,p.y,1000,2000);assert(near(m.markerX,p.x)&&near(m.markerY,p.y));
  auto extent=m.visibleHalfExtents(800,600,scale);for(float sx:{-400.f,400.f})for(float sy:{-300.f,300.f}){auto w=m.screenOffsetToWorld(sx,sy,scale);assert(std::abs(w.x-m.x)<=extent.x+.002f&&std::abs(w.y-m.y)<=extent.y+.002f);}
 }
 m.setRotation(-15);assert(m.rotation==345);m.rotate(30);assert(m.rotation==15);m.reset(1000,2000);assert(m.rotation==0&&m.zoom==1);
 m.reset(1000,2000);m.setRotation(37);auto a=m.screenOffsetToWorld(100,-80,m.scale(800,600,1000,2000));m.scrollAt(6,100,-80,800,600,1000,2000);auto b=m.screenOffsetToWorld(100,-80,m.scale(800,600,1000,2000));assert(near(a.x,b.x)&&near(a.y,b.y));
 MapTwist t;assert(t.step(1,2,{0,0},{100,0})==0);assert(near(t.step(1,2,{0,0},{0,100}),90));
 // Pointer order swaps and crossing the +/-180 seam must not jump.
 assert(near(t.step(2,1,{0,100},{0,0}),0));assert(near(t.step(1,2,{0,0},{-100,1}),89.427f));assert(near(t.step(1,2,{0,0},{-100,-1}),1.146f));
 assert(t.step(1,3,{0,0},{0,100})==0);assert(t.step(1,3,{0,0},{1,1})==0&&!t.tracking);assert(t.step(1,3,{0,0},{100,0})==0);t.clear();assert(!t.tracking);
}
