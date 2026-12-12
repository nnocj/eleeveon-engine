#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace eleeveon::engine {
enum class SurfaceMaterial { Plaster, Concrete, Metal, Wood, Glass, Roof };
struct SurfaceProperties { float roughness, metallic; int variation; };
inline constexpr SurfaceProperties surfaceProperties(SurfaceMaterial m) {
 switch(m){case SurfaceMaterial::Concrete:return {.9f,0,22};case SurfaceMaterial::Metal:return {.35f,.8f,12};case SurfaceMaterial::Wood:return {.75f,0,28};case SurfaceMaterial::Glass:return {.12f,0,4};case SurfaceMaterial::Roof:return {.65f,.15f,20};default:return {.85f,0,10};}
}
inline int surfaceTexel(SurfaceMaterial m,unsigned x,unsigned y){
 auto p=surfaceProperties(m); std::uint32_t h=x*374761393u+y*668265263u+static_cast<unsigned>(m)*1274126177u; h=(h^(h>>13))*1274126177u; h^=h>>16;
 int grain=int(h%unsigned(p.variation+1)); if(m==SurfaceMaterial::Wood)grain=(grain+int((x%8)*3))/2; if(m==SurfaceMaterial::Roof && y%8==0)grain+=12; return std::clamp(255-grain,0,255);
}
struct NormalTexel { std::uint8_t r,g,b; };
inline NormalTexel surfaceNormal(SurfaceMaterial m,unsigned x,unsigned y){
 const float strength=m==SurfaceMaterial::Glass?0.f:0.65f;
 float dx=(surfaceTexel(m,(x+1)%64,y%64)-surfaceTexel(m,(x+63)%64,y%64))*strength/255.f;
 float dy=(surfaceTexel(m,x%64,(y+1)%64)-surfaceTexel(m,x%64,(y+63)%64))*strength/255.f;
 float len=std::sqrt(1+dx*dx+dy*dy);
 auto enc=[](float v){return static_cast<std::uint8_t>(std::clamp(std::lround((v*.5f+.5f)*255.f),0l,255l));};
 return {enc(-dx/len),enc(-dy/len),enc(1/len)};
}
}
