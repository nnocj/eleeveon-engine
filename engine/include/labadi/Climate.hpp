#pragma once
#include <algorithm>
#include <cstdint>
namespace labadi {
enum class DayPhase {Night,Dawn,Morning,Afternoon,Evening,Dusk};
enum class Season {Dry,LongRains,ShortDry,ShortRains};
enum class Weather {Clear,Cloudy,Rain,Storm,Haze};
struct ClimateSnapshot {DayPhase phase;Season season;Weather weather; float daylight;int day;int minute;};
inline DayPhase phaseOfDay(int minute){
 int m=(minute%1440+1440)%1440;
 if(m<300||m>=1140)return DayPhase::Night;
 if(m<390)return DayPhase::Dawn;
 if(m<720)return DayPhase::Morning;
 if(m<1020)return DayPhase::Afternoon;
 if(m<1080)return DayPhase::Evening;
 return DayPhase::Dusk;
}
inline Season seasonOfDay(int day){
 int d=((std::max(1,day)-1)%120);
 if(d<36)return Season::Dry;
 if(d<77)return Season::LongRains;
 if(d<92)return Season::ShortDry;
 return Season::ShortRains;
}
inline ClimateSnapshot climateAt(int day,int minute,int region=0){
 day=std::max(1,day);minute=(minute%1440+1440)%1440;
 auto season=seasonOfDay(day);
 // Deterministic day-by-day weather; New Site highlands receive slightly more rain.
 std::uint32_t seed=std::uint32_t(day)*1664525u+1013904223u+std::uint32_t(std::max(0,region))*2654435761u;
 int chance=int((seed^(seed>>13))%100u);
 int rainChance=(season==Season::LongRains?53:season==Season::ShortRains?42:season==Season::ShortDry?20:12)+(region==1?12:0);
 Weather weather=Weather::Clear;
 if(chance<rainChance/5)weather=Weather::Storm;
 else if(chance<rainChance)weather=Weather::Rain;
 else if(chance<rainChance+25)weather=Weather::Cloudy;
 else if(season==Season::Dry&&chance>86)weather=Weather::Haze;
 auto phase=phaseOfDay(minute);
 float daylight=0.0f;
 if(minute>=300&&minute<1140){
   if(minute<420)daylight=(minute-300)/120.0f;
   else if(minute>1020)daylight=(1140-minute)/120.0f;
   else daylight=1.0f;
 }
 return {phase,season,weather,std::clamp(daylight,0.0f,1.0f),day,minute};
}
}
