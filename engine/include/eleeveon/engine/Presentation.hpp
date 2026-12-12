#pragma once
#include <algorithm>
namespace eleeveon::engine {
struct Presentation {
 enum class Phase { Studio, Engine, Title };
 float elapsed=0;
 static constexpr float studioDuration=3.2f, introDuration=6.0f;
 void step(float dt){elapsed=std::min(introDuration,elapsed+std::max(0.f,dt));}
 void skip(){elapsed=introDuration;}
 Phase phase()const{return elapsed<studioDuration?Phase::Studio:elapsed<introDuration?Phase::Engine:Phase::Title;}
 float progress()const{return phase()==Phase::Studio?elapsed/studioDuration:phase()==Phase::Engine?(elapsed-studioDuration)/(introDuration-studioDuration):1.f;}
 float opacity()const{float p=progress();return phase()==Phase::Title?1.f:std::clamp(std::min(p*5.f,(1.f-p)*5.f),0.f,1.f);}
};
}
