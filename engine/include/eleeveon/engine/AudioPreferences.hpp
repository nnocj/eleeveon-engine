#pragma once
#include "AudioMixer.hpp"
#include <array>
#include <fstream>
#include <string>
namespace eleeveon::engine {
struct AudioPreferences {
 static constexpr int count=13;
 static constexpr std::array<const char*,count> names{"Master","Music","Radio","Dialogue","Environment","Vehicle","Interface","Cinematic","Airport announcements","Mission control","Rocket / reentry","Suit / cabin","Aircraft engines"};
 std::array<float,count> levels{1,1,1,1,1,1,1,1,1,1,1,1,1};
 bool muted=false, subtitles=true;
 int language=0; // 0 bilingual, 1 English, 2 French
 bool load(const std::string& path){std::ifstream f(path);std::string tag;AudioPreferences next;if(!(f>>tag)||(tag!="LABADI_AUDIO_1"&&tag!="ZEVOTU_AUDIO_2"))return false;int n=tag=="LABADI_AUDIO_1"?8:count;for(int i=0;i<n;++i){auto& v=next.levels[i];if(!(f>>v)||!std::isfinite(v)||v<0||v>1)return false;}if(n==count){int m,s;if(!(f>>m>>s>>next.language)||m<0||m>1||s<0||s>1||next.language<0||next.language>2)return false;next.muted=m;next.subtitles=s;}*this=next;return true;}
 bool save(const std::string& path)const{std::ofstream f(path);f<<"ZEVOTU_AUDIO_2";for(float v:levels)f<<' '<<v;f<<' '<<muted<<' '<<subtitles<<' '<<language<<'\n';f.close();return bool(f);}
 void adjust(int i,float delta){if(i>=0&&i<count&&std::isfinite(delta))levels[i]=std::clamp(levels[i]+delta,0.f,1.f);}
 void apply(AudioMixer& m,float musicVolume){m.setMaster(levels[0]);m.muteMaster(muted);for(int i=1;i<count;++i)m.set(static_cast<AudioBus>(i-1),levels[i]*((i==1||i==2||i==7)?musicVolume:1.f));}
};
}
