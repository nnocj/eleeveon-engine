#include "eleeveon/engine/AudioPreferences.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){AudioPreferences p;AudioMixer m;p.adjust(0,-.5f);p.adjust(2,-.5f);p.apply(m,.8f);assert(std::abs(m.gain(AudioBus::Radio)-.2f)<.001f);assert(std::abs(m.gain(AudioBus::Vehicle)-.5f)<.001f);p.adjust(2,-5);p.apply(m,1);assert(m.gain(AudioBus::Radio)==0);p.adjust(0,5);p.apply(m,1);assert(m.gain(AudioBus::Vehicle)==1);}
