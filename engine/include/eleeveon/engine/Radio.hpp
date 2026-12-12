#pragma once
#include <array>
#include <cmath>
#include <cstddef>
namespace eleeveon::engine {
struct RadioStation {const char* name; const char* file; double seconds;};
inline constexpr std::array<RadioStation,8> radioStations{{
{"Labadi Gold FM","gold.wav",16},{"Urban Pulse","urban.wav",16},{"Midnight Drive","midnight.wav",16},{"Radio Nouvelle","nouvelle.wav",16},{"Bruku Waves","bruku.wav",16},{"Labadi News","news.wav",16},{"Street Rhythm","street.wav",16},{"Log Drum FM","logdrum.wav",16}}};
class RadioClock {
 std::array<double,8> positions_{}; int selected_=-1;
public:
 int selected()const{return selected_;}
 void next(){selected_=(selected_+2)%9-1;}
 void tick(double dt){if(!std::isfinite(dt)||dt<=0)return;for(std::size_t i=0;i<positions_.size();++i)positions_[i]=std::fmod(positions_[i]+dt,radioStations[i].seconds);}
 double position(std::size_t i)const{return positions_.at(i);}
};
}
