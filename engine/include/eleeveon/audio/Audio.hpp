#pragma once
#include "eleeveon/math/Math.hpp"
#include "eleeveon/assets/Assets.hpp"
#include <memory>
#include <functional>
#include <vector>
namespace eleeveon::audio {
struct Clip {unsigned sampleRate=48000,channels=1;std::vector<float> samples;void validate()const;};
Clip readWav(const std::vector<std::uint8_t>&); // RIFF PCM16 mono/stereo
Clip loadWav(const assets::Resolver&,const std::string& id);
Clip tone(double hz,double seconds,unsigned rate=48000);
struct Listener {math::Vec3 position{},right{1,0,0};};
struct VoiceOptions {double gain=1;bool loop=false,spatial=false;math::Vec3 position{};double referenceDistance=1;};
class Mixer {
 struct Voice {std::uint64_t id;std::shared_ptr<const Clip> clip;VoiceOptions options;double cursor=0;};
 unsigned rate_;double master_=1;Listener listener_;std::uint64_t next_=1;std::vector<Voice> voices_;
public:
 explicit Mixer(unsigned rate=48000);
 unsigned sampleRate()const{return rate_;}
 void master(double gain);void listener(Listener value);
 std::uint64_t play(std::shared_ptr<const Clip>,VoiceOptions={});
 bool gain(std::uint64_t,double);
 bool stop(std::uint64_t);bool position(std::uint64_t,math::Vec3);
 std::size_t active()const{return voices_.size();}
 std::vector<float> render(std::size_t frames); // interleaved stereo, clamped [-1,1]
};
std::vector<std::int16_t> pcm16(const std::vector<float>&);
// Optional native output; synchronous, bounded buffers. Call off GUI thread for long clips.
// A pull callback supplies one interleaved stereo block, or empty to stop.
using StreamSource=std::function<std::vector<std::int16_t>()>;
void streamNative(const StreamSource&,unsigned rate,const std::string& device="default");
void playNative(const std::vector<std::int16_t>& stereo,unsigned rate,const std::string& device="default");
}
