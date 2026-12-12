#include "eleeveon/engine/AudioPreferences.hpp"
#include <cassert>
#include <cstdio>
using namespace eleeveon::engine;
int main(){const char* path="test-audio-preferences.tmp";AudioPreferences p,q;p.adjust(2,-.4f);p.levels[8]=.3f;p.muted=true;p.subtitles=false;p.language=2;assert(p.save(path));assert(q.load(path));assert(q.muted&&!q.subtitles&&q.language==2);assert(std::abs(q.levels[8]-.3f)<.001f);AudioMixer m;q.apply(m,1);assert(m.gain(AudioBus::Airport)==0);q.muted=false;q.apply(m,1);assert(std::abs(m.gain(AudioBus::Airport)-.3f)<.001f);assert(std::abs(q.levels[2]-.6f)<.001f);{std::ofstream f(path);f<<"LABADI_AUDIO_1 1 1 -3";}assert(!q.load(path));assert(std::abs(q.levels[2]-.6f)<.001f);{std::ofstream f(path);f<<"LABADI_AUDIO_1 1 1 1 1 1 1 1 1";}assert(q.load(path));assert(q.levels[8]==1&&!q.muted&&q.subtitles);std::remove(path);}
