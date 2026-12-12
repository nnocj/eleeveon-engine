#include "eleeveon/engine/MissionAudio.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){MissionAudioEvents e;MissionAudioState s;assert(e.update(true,s)==1);assert(e.update(true,s)==0);s.launched=true;assert(e.update(true,s)==2);s.orbit=true;assert(e.update(true,s)==8);s.eva=true;assert(e.update(true,s)==256);s.eva=false;assert(e.update(true,s)==512);s.emergency=true;assert(e.update(true,s)==1024);assert(e.update(false,s)==0);assert(e.update(true,{})==1);}
