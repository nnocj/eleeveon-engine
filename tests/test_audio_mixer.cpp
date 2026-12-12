#include "eleeveon/engine/AudioMixer.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){AudioMixer m;m.setMaster(.5f);m.set(AudioBus::Music,.4f);assert(std::abs(m.gain(AudioBus::Music)-.2f)<.001f);assert(m.gain(AudioBus::Radio)==.5f);m.mute(AudioBus::Music,true);assert(m.gain(AudioBus::Music)==0);m.muteMaster(true);assert(m.gain(AudioBus::Radio)==0);m.muteMaster(false);m.set(AudioBus::Radio,2);assert(m.gain(AudioBus::Radio)==.5f);assert(spatialGain({}, {0,0,100},0).gain==0);assert(spatialGain({}, {1,0,0},0).pan==1);assert(spatialGain({}, {-1,0,0},0).pan==0);assert(spatialGain({}, {},0).pan==.5f);}
