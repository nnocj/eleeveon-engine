#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace eleeveon::engine {
struct HumanPoint {float x,y,z;};
struct HumanDesign {float height, shoulder, hip; unsigned skin, clothing, hair;};
inline HumanDesign humanDesign(uint32_t id){uint32_t n=id*1664525u+1013904223u; return {1.52f+float((n>>8)%39)*.01f,.34f+float((n>>16)%9)*.01f,.25f+float((n>>20)%8)*.01f,(n>>4)%5,(n>>12)%6,(n>>24)%3};}
inline float humanCollisionHeight(float crouch){return 4.2f*(1.f-.19f*std::clamp(crouch,0.f,1.f));}
// Limit standing posture to available headroom; never force a taller pose.
inline float safeCrouch(float requested,float headroom){return std::max(std::clamp(requested,0.f,1.f),std::clamp((1.f-headroom/4.2f)/.19f,0.f,1.f));}
struct HumanPose {HumanPoint head,neck,pelvis,shoulder[2],elbow[2],hand[2],hip[2],knee[2],foot[2];};
inline HumanPose humanPose(HumanDesign d,float phase,float motion,float run=0,float crouch=0,float air=0,float landing=0){
 HumanPose p{};float h=d.height;motion=std::clamp(motion,0.f,1.f);run=std::clamp(run,0.f,1.f);crouch=std::clamp(crouch,0.f,1.f);
 air=std::clamp(air,0.f,1.f);landing=std::clamp(landing,0.f,1.f);motion*=1-air;
 float drop=h*(.19f*crouch+.07f*landing+.012f*motion*(1-std::cos(2*phase))),lean=h*(.045f*run+.10f*crouch);
 p.head={0,h*.94f-drop,lean};p.neck={0,h*.83f-drop,lean*.8f};p.pelvis={0,h*.52f-drop,-lean*.2f};
 for(int i=0;i<2;++i){float s=i?1.f:-1.f,w=std::sin(phase)*s*motion,a=w*(.48f+.35f*run),b=std::max(0.f,-w)*(.65f+.55f*run);
 p.shoulder[i]={s*d.shoulder/2,h*.79f-drop,lean*.7f};
 p.elbow[i]={s*d.shoulder*.57f,p.shoulder[i].y-h*.17f*std::cos(a),p.shoulder[i].z-h*.17f*std::sin(a)};
 float elbow=a-.65f*air-.15f-.95f*run*motion-.25f*crouch;
 p.hand[i]={p.elbow[i].x,p.elbow[i].y-h*.16f*std::cos(elbow),p.elbow[i].z-h*.16f*std::sin(elbow)};
 p.hip[i]={s*d.hip/2,p.pelvis.y,p.pelvis.z};float thigh=a+.75f*crouch+.65f*air;
 p.knee[i]={p.hip[i].x,p.hip[i].y-h*.24f*std::cos(thigh),p.hip[i].z+h*.24f*std::sin(thigh)};
 p.foot[i]={p.hip[i].x,std::max(h*.035f,p.knee[i].y-h*.245f*std::cos(thigh-b-1.4f*crouch-1.1f*air)),p.knee[i].z+h*.245f*std::sin(thigh-b-1.4f*crouch-1.1f*air)};
 }return p;
}
inline HumanPose ridingPose(HumanDesign d,bool motorcycle){
 auto p=humanPose(d,0,0);float h=d.height;
 p.pelvis={0,h*.48f,0};p.neck={0,h*.79f,h*.09f};p.head={0,h*.90f,h*.12f};
 for(int i=0;i<2;++i){float sign=i?1.f:-1.f;
 p.shoulder[i]={sign*d.shoulder/2,h*.75f,h*.08f};
 p.elbow[i]={sign*d.shoulder*.62f,h*.64f,h*.18f};
 p.hand[i]={sign*d.shoulder*.70f,h*.68f,h*.31f};
 p.hip[i]={sign*d.hip/2,h*.48f,0};
 p.knee[i]={sign*d.hip*(motorcycle?.85f:.55f),h*.35f,h*.22f};
 p.foot[i]={p.knee[i].x,h*.12f,motorcycle?-.03f:h*.30f};
 }return p;
}

inline HumanPose blendHumanPose(const HumanPose& a,const HumanPose& b,float t){
 t=std::clamp(t,0.f,1.f);auto mix=[&](HumanPoint x,HumanPoint y){return HumanPoint{x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t,x.z+(y.z-x.z)*t};};HumanPose p{};
 p.head=mix(a.head,b.head);p.neck=mix(a.neck,b.neck);p.pelvis=mix(a.pelvis,b.pelvis);
 for(int i=0;i<2;++i){p.shoulder[i]=mix(a.shoulder[i],b.shoulder[i]);p.elbow[i]=mix(a.elbow[i],b.elbow[i]);p.hand[i]=mix(a.hand[i],b.hand[i]);p.hip[i]=mix(a.hip[i],b.hip[i]);p.knee[i]=mix(a.knee[i],b.knee[i]);p.foot[i]=mix(a.foot[i],b.foot[i]);}return p;
}
struct BoardingTransition {
 float elapsed=0; bool active=false, entering=false;
 void start(bool enter){elapsed=0;active=true;entering=enter;}
 float progress() const {float t=std::clamp(elapsed/.65f,0.f,1.f);return t*t*(3-2*t);}
 float seated() const {return entering?progress():1-progress();}
 bool step(float dt){elapsed+=std::max(0.f,dt);if(elapsed>=.65f){active=false;return true;}return false;}
};

}
