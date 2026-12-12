#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
namespace eleeveon::engine {
enum class LightingMode { Auto, Day, Night };
inline int lightingMinute(LightingMode mode,int minute){return mode==LightingMode::Day?720:mode==LightingMode::Night?0:minute;}
struct PlayerPreferences {
 float run=1.5f, drive=1.f, fly=1.f, mapX=0.f, mapY=1.f;
 LightingMode lighting=LightingMode::Auto;
 const char* lightingName() const {return lighting==LightingMode::Day?"Day only":lighting==LightingMode::Night?"Night only":"Automatic";}
 std::array<float,4> values{1.f,.38f,.58f,1.f};
 static constexpr std::array<const char*,4> names{"Walking speed","Vehicle steering","Camera sensitivity","Map label density"};
 bool load(const std::string& path){std::ifstream f(path);std::string tag;auto next=values;if(!(f>>tag)||(tag!="LABADI_PLAYER_1"&&tag!="LABADI_PLAYER_2"&&tag!="LABADI_PLAYER_3"))return false;for(int i=0;i<4;++i)if(!(f>>next[i])||!std::isfinite(next[i])||next[i]<(i==3?0.f:.1f)||next[i]>(i==3?2.f:1.5f)||(i==3&&next[i]!=std::floor(next[i])))return false;int mode=0;if(tag!="LABADI_PLAYER_1"&&(!(f>>mode)||mode<0||mode>2))return false;float r=1.5f,d=1.f,a=1.f,x=0.f,y=1.f;if(tag=="LABADI_PLAYER_3"){if(!(f>>r>>d>>a>>x>>y))return false;for(float v:{r,d,a})if(!std::isfinite(v)||v<.1f||v>3.f)return false;for(float v:{x,y})if(!std::isfinite(v)||v<0||v>1)return false;}run=r;drive=d;fly=a;mapX=x;mapY=y;values=next;lighting=static_cast<LightingMode>(mode);return true;}
 bool save(const std::string& path)const{std::ofstream f(path);f<<"LABADI_PLAYER_3";for(float v:values)f<<' '<<v;f<<' '<<int(lighting)<<' '<<run<<' '<<drive<<' '<<fly<<' '<<mapX<<' '<<mapY<<'\n';f.close();return bool(f);}
 void adjust(int i,int direction){if(i>=5&&i<=7){float& v=i==5?run:i==6?drive:fly;v=std::clamp(v+direction*.1f,.1f,3.f);return;}if(i==4){lighting=static_cast<LightingMode>((int(lighting)+(direction<0?2:1))%3);return;}if(i>=0&&i<4)values[i]=std::clamp(values[i]+direction*(i==3?1.f:.1f),i==3?0.f:.1f,i==3?2.f:1.5f);}
};
}
