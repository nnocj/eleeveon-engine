#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace eleeveon::engine {
enum class AudioBus { Music, Radio, Dialogue, Environment, Vehicle, Interface, Cinematic, Airport, Mission, Rocket, Suit, Aircraft, Count };
struct AudioPosition { float x{},y{},z{}; };
struct SpatialGain { float gain{}, pan{.5f}; };
inline SpatialGain spatialGain(AudioPosition listener, AudioPosition source, float heading, float nearDistance=2.f,float farDistance=80.f){
 float x=source.x-listener.x,y=source.y-listener.y,z=source.z-listener.z;
 float d=std::sqrt(x*x+y*y+z*z); nearDistance=std::max(0.f,nearDistance);farDistance=std::max(nearDistance+.01f,farDistance);
 float t=std::clamp((d-nearDistance)/(farDistance-nearDistance),0.f,1.f);
 float horizontal=std::sqrt(x*x+z*z);float side=horizontal>.001f?(x*std::cos(heading)-z*std::sin(heading))/horizontal:0.f;
 return {(1.f-t)*(1.f-t),std::clamp(.5f+.5f*side,0.f,1.f)};
}
class AudioMixer {
 std::array<float,static_cast<std::size_t>(AudioBus::Count)> gains_{};
 std::array<bool,static_cast<std::size_t>(AudioBus::Count)> muted_{};
 float master_=1.f; bool masterMuted_=false;
 static float clamp(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
public:
 AudioMixer(){gains_.fill(1.f);}
 void setMaster(float v){master_=clamp(v);} void muteMaster(bool v){masterMuted_=v;}
 void set(AudioBus b,float v){gains_.at(static_cast<std::size_t>(b))=clamp(v);}
 void mute(AudioBus b,bool v){muted_.at(static_cast<std::size_t>(b))=v;}
 float gain(AudioBus b,float source=1.f)const{auto i=static_cast<std::size_t>(b);return masterMuted_||muted_.at(i)?0.f:master_*gains_.at(i)*clamp(source);}
};
}
