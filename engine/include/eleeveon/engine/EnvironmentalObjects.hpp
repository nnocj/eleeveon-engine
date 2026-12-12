#pragma once
#include <vector>
#include <array>
#include <stdexcept>
#include <cmath>
#include <algorithm>
namespace eleeveon::engine {
enum class StreetKind { Bench, Bin, Shelter, Pole, Drain, Fence, Stall, Streetlight, Sign, Billboard, Transformer, WaterTank, Charging, Playground, Gate, Toilet, FuelPump, Parking, Crossing, Terminal, Pitch, Count };
struct StreetBox { float x,y,z,w,h,d; unsigned material; };
inline std::vector<StreetBox> streetGeometry(StreetKind k){
 switch(k){
 case StreetKind::Bench:return {{0,.48f,0,1.8f,.12f,.48f,0},{0,.83f,-.22f,1.8f,.35f,.09f,0},{-.65f,.22f,0,.12f,.44f,.4f,1},{.65f,.22f,0,.12f,.44f,.4f,1}};
 case StreetKind::Bin:return {{0,.48f,0,.55f,.96f,.55f,2},{0,1,0,.65f,.12f,.65f,1}};
 case StreetKind::Shelter:return {{-1.4f,1.25f,-.55f,.12f,2.5f,.12f,1},{1.4f,1.25f,-.55f,.12f,2.5f,.12f,1},{0,2.55f,0,3.2f,.15f,1.6f,3},{0,1.4f,-.6f,2.8f,1.8f,.08f,4},{0,.48f,-.25f,2.3f,.12f,.45f,0}};
 case StreetKind::Pole:return {{0,3.5f,0,.23f,7,.23f,1},{0,6.7f,0,1.3f,.13f,.13f,1}};
 case StreetKind::Drain:return {{0,.04f,0,2.8f,.08f,.55f,5},{0,.12f,-.32f,2.8f,.24f,.1f,1},{0,.12f,.32f,2.8f,.24f,.1f,1}};
 case StreetKind::Fence:return {{-1.2f,.65f,0,.12f,1.3f,.12f,1},{1.2f,.65f,0,.12f,1.3f,.12f,1},{0,.9f,0,2.4f,.12f,.1f,0},{0,.4f,0,2.4f,.12f,.1f,0}};
 case StreetKind::Stall:return {{0,.5f,0,1.8f,1, .8f,0},{-.8f,1.5f,0,.08f,1.1f,.08f,1},{.8f,1.5f,0,.08f,1.1f,.08f,1},{0,2.1f,0,2.3f,.15f,1.5f,3}};

 case StreetKind::Streetlight:return {{0,3,0,.18f,6,.18f,1},{.55f,5.95f,0,1.3f,.18f,.3f,1},{1.05f,5.82f,0,.45f,.12f,.3f,4}};
 case StreetKind::Sign:return {{0,1.4f,0,.12f,2.8f,.12f,1},{0,2.5f,0,1.5f,.65f,.12f,3}};
 case StreetKind::Billboard:return {{0,2,0,.35f,4,.35f,1},{0,4,0,4,1.8f,.2f,3}};
 case StreetKind::Transformer:return {{0,.15f,0,1.4f,.3f,1.2f,1},{0,.9f,0,1.2f,1.2f,1,2}};
 case StreetKind::WaterTank:return {{0,.15f,0,2,.3f,2,1},{0,1.3f,0,1.7f,2,1.7f,3}};
 case StreetKind::Charging:return {{0,.75f,0,.45f,1.5f,.4f,2},{0,1.2f,.22f,.28f,.3f,.05f,4}};
 case StreetKind::Playground:return {{-1,1.2f,0,.15f,2.4f,.15f,1},{1,1.2f,0,.15f,2.4f,.15f,1},{0,2.4f,0,2.2f,.15f,.15f,3},{0,.65f,0,.6f,.12f,.4f,0}};
 case StreetKind::Gate:return {{-1.4f,1,0,.2f,2,.2f,1},{1.4f,1,0,.2f,2,.2f,1},{0,.9f,0,2.6f,.12f,.1f,1}};
 case StreetKind::Toilet:return {{0,1.2f,0,1.4f,2.4f,1.5f,3},{0,2.45f,0,1.6f,.1f,1.7f,1}};
 case StreetKind::FuelPump:return {{0,.8f,0,.65f,1.6f,.5f,3},{0,1.25f,.27f,.4f,.35f,.05f,4}};
 case StreetKind::Parking:return {{0,.025f,0,2.5f,.05f,5,5},{-1.2f,.06f,0,.08f,.02f,5,4},{1.2f,.06f,0,.08f,.02f,5,4}};
 case StreetKind::Crossing:return {{0,.015f,0,.4f,.03f,3,4},{.8f,.015f,0,.4f,.03f,3,4},{-.8f,.015f,0,.4f,.03f,3,4}};
 case StreetKind::Terminal:return {{-2,1.5f,0,.2f,3,.2f,1},{2,1.5f,0,.2f,3,.2f,1},{0,3,0,4.5f,.2f,2.5f,3},{0,.5f,-.6f,3,.15f,.5f,0}};
 case StreetKind::Pitch:return {{-1.5f,1,0,.12f,2,.12f,4},{1.5f,1,0,.12f,2,.12f,4},{0,2,0,3.1f,.12f,.12f,4}};
 case StreetKind::Count:break;
 }return {};
}
// Immutable, bounded geometry cache: one entry per kind and detail level.
inline const std::vector<StreetBox>& cachedStreetGeometry(StreetKind kind, bool simplified=false){
 constexpr auto count=static_cast<unsigned>(StreetKind::Count);
 static const auto cache=[](){
  std::array<std::vector<StreetBox>,count*2> result{};
  for(unsigned i=0;i<count;++i){
   result[i]=streetGeometry(static_cast<StreetKind>(i));
   auto& low=result[i+count];
   for(auto b:result[i]) if(b.w*b.h*b.d>=.035f) low.push_back(b);
   if(low.empty()) low=result[i];
  }
  return result;
 }();
 auto i=static_cast<unsigned>(kind); if(i>=count) throw std::out_of_range("street kind");
 return cache[i+(simplified?count:0)];
}
struct StreetBounds {float minX,minY,minZ,maxX,maxY,maxZ; bool solid;};
inline StreetBounds streetBounds(StreetKind kind){
 const auto& boxes=cachedStreetGeometry(kind); const auto& b=boxes.front();
 StreetBounds out{b.x-b.w/2,b.y-b.h/2,b.z-b.d/2,b.x+b.w/2,b.y+b.h/2,b.z+b.d/2,kind!=StreetKind::Parking&&kind!=StreetKind::Crossing&&kind!=StreetKind::Drain};
 for(auto q:boxes){out.minX=std::min(out.minX,q.x-q.w/2);out.minY=std::min(out.minY,q.y-q.h/2);out.minZ=std::min(out.minZ,q.z-q.d/2);out.maxX=std::max(out.maxX,q.x+q.w/2);out.maxY=std::max(out.maxY,q.y+q.h/2);out.maxZ=std::max(out.maxZ,q.z+q.d/2);}
 return out;
}
inline StreetKind roadsideKind(unsigned seed){constexpr StreetKind kinds[]={StreetKind::Bench,StreetKind::Bin,StreetKind::Shelter,StreetKind::Pole,StreetKind::Drain,StreetKind::Fence,StreetKind::Stall,StreetKind::Streetlight,StreetKind::Sign,StreetKind::Transformer,StreetKind::Charging};return kinds[seed%(sizeof(kinds)/sizeof(kinds[0]))];}
struct StreetPoint {float x,z;};
inline StreetPoint roadsidePoint(StreetPoint a,StreetPoint b,float u,float offset){float dx=b.x-a.x,dz=b.z-a.z,l=std::hypot(dx,dz);if(l<.001f)return a;return {a.x+dx*u-dz/l*offset,a.z+dz*u+dx/l*offset};}
}
