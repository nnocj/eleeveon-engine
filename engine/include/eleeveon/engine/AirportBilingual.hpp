#pragma once
#include "AirportAudio.hpp"
namespace eleeveon::engine {
// Queue one French repeat per English call, expiring when its schedule cue changes.
class AirportBilingualScheduler {
 AirportAudioScheduler english;
 int pending=-1;
public:
 int update(double time,bool audible,bool busy){
  if(!audible) pending=-1;
  if(pending>=0 && airportAudioCue(time,pending/4)!=pending%4) pending=-1;
  int cue=english.update(time,audible,busy);
  if(cue>=0){pending=cue;return cue;}
  if(audible&&!busy&&pending>=0){int result=pending+8;pending=-1;return result;}
  return -1;
 }
};
}
