#include "eleeveon/engine/AirportAudio.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){AirportAudioScheduler s;assert(s.update(850,true,false)==0);assert(s.update(851,true,false)==-1);assert(s.update(890,true,true)==-1);assert(s.update(891,true,false)==-1);assert(s.update(900,true,false)==2);assert(s.update(1150,true,false)==3);assert(s.update(1300,false,false)==-1);assert(s.update(1301,true,false)==-1);assert(airportAudioCue(1300,1)==0);}
