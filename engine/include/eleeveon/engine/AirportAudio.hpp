#pragma once
#include "FlightPresentation.hpp"
#include <array>
#include <cstring>
namespace eleeveon::engine {
inline int airportAudioCue(double time,int aircraft){auto b=airportBoard(time,aircraft);if(!std::strcmp(b.announcement,"Boarding now"))return 0;if(!std::strcmp(b.announcement,"Final boarding call"))return 1;if(!std::strcmp(b.announcement,"Departure imminent"))return 2;if(!std::strcmp(b.announcement,"Flight has arrived"))return 3;return -1;}
class AirportAudioScheduler {
 std::array<int,2> last{{-1,-1}};
public:
 int update(double time,bool audible,bool busy){int result=-1;for(int i=0;i<2;++i){int cue=airportAudioCue(time,i);if(cue!=last[i]&&cue>=0&&audible&&!busy&&result<0)result=i*4+cue;last[i]=cue;}return result;}
};
}
