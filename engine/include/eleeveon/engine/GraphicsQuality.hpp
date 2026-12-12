#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
inline int desktopFrameTarget=60;
struct GraphicsQuality {const char* name; int rainLimit; int waveRadius; float actorRange; bool waterShader; bool contactShadows; bool projectedShadows; bool surfaceTextures;};
inline constexpr GraphicsQuality graphicsProfiles[]={{"Low",100,6,140,false,false,false,false},{"Medium",200,9,180,true,true,false,false},{"High",350,12,220,true,true,true,true},{"Ultra",500,15,260,true,true,true,true}};
inline constexpr GraphicsQuality economyProfile{"Economy",35,3,85,false,false,false,false};
inline constexpr const GraphicsQuality& graphicsQuality(int i){return i<0?economyProfile:graphicsProfiles[i>3?3:i];}
inline constexpr float skylineRange(const GraphicsQuality& q){
#ifdef __ANDROID__
 return q.actorRange<100?850.f:q.actorRange<160?1250.f:q.actorRange<200?1700.f:2200.f;
#else
 return q.actorRange<100?1400.f:q.actorRange<160?1800.f:q.actorRange<200?2200.f:2800.f;
#endif
}
inline constexpr float roadViewRange(const GraphicsQuality& q){
#ifdef __ANDROID__
 return q.actorRange<100?450.f:q.actorRange<160?650.f:q.actorRange<200?900.f:1200.f;
#else
 return q.actorRange<100?650.f:q.actorRange<160?900.f:q.actorRange<200?1200.f:1600.f;
#endif
}
inline float shadowLength(float height,float sunY){return std::clamp(height*std::sqrt(std::max(0.f,1-sunY*sunY))/std::max(.15f,sunY),0.f,height*4.f);}
inline float directionalShade(float nx,float ny,float nz,float sx,float sy,float sz,float daylight){float n=std::sqrt(nx*nx+ny*ny+nz*nz);if(n<1e-6f)return 1;float dot=std::clamp((nx*sx+ny*sy+nz*sz)/n,0.f,1.f);return 1-.32f*std::clamp(daylight,0.f,1.f)*(1-dot);}
}
