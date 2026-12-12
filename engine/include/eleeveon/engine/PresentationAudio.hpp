#pragma once
#include <algorithm>
namespace eleeveon::engine {
enum class IntroCue { Studio, Engine, Montage, Menu, Gameplay };
inline IntroCue introCue(bool cover, float elapsed, bool montageDone, bool atlasReady){
 if(!cover)return IntroCue::Gameplay;
 if(elapsed<3.2f)return IntroCue::Studio;
 if(elapsed<6.f)return IntroCue::Engine;
 return !montageDone&&atlasReady?IntroCue::Montage:IntroCue::Menu;
}
inline float fadeGain(float current,float target,float dt){
 const float step=std::max(0.f,dt)*1.5f;
 return current+std::clamp(target-current,-step,step);
}
}
