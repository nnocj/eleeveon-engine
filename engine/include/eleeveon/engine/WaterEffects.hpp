#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
inline float underwaterTint(float cameraHeight,float surface,bool wet){return wet?std::clamp((surface-cameraHeight)*.12f,0.f,.65f):0.f;}
struct SprayPoint {float x,y,z,alpha;};
inline SprayPoint waterfallSpray(int i,float time){
 float t=time*.7f+i*.618034f; t-=std::floor(t);
 float angle=i*2.399963f;
 return {std::cos(angle)*t*2.5f,4.f*t*(1.f-t),std::sin(angle)*t*2.5f,1.f-t};
}
// Bounded procedural swimming strokes and surface droplets, in metres.
inline float swimStroke(float time,float motion){return std::sin(time*6.f)*std::clamp(motion,0.f,1.f);}
inline SprayPoint swimSplash(int i,float time,float motion){
 float t=time*1.8f+i*.618034f;t-=std::floor(t);float a=i*2.399963f;
 float m=std::clamp(motion,0.f,1.f);return {std::cos(a)*t*m,2.f*t*(1.f-t)*m,std::sin(a)*t*m,(1.f-t)*m};
}
inline float weedSway(float time,int i){return .18f*std::sin(time*1.3f+i*2.399963f);}
}
