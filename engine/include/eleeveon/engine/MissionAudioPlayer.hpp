#pragma once
#include "MissionAudio.hpp"
#include "MissionBriefing.hpp"
#include "MissionEffectPolicy.hpp"
#include "AerospaceView.hpp"
#include "AudioMixer.hpp"
#include <string>
namespace eleeveon::engine::space {
struct MissionAudioPlayer {
 MissionAudioEvents events; MissionBriefing briefing; TransferMilestones milestones; AltitudeMilestones altitudeMilestones; double nextRoutine=0; unsigned seenBoarding=0; int seenAscent=0; std::array<Sound,5> ascentVoice{}; Sound boarding{}; std::array<Sound,31> reports{}; int report=-1, queued=-1; double textUntil=0; std::string status; std::array<Sound,11> voices{}; std::array<Sound,4> effects{}; unsigned pending=0; int current=-1; bool wasActive=false;
 void load(){if(!IsAudioDeviceReady())return;for(int i=0;i<5;++i){auto p="assets/audio/mission/ascent"+std::to_string(i)+".wav";if(FileExists(p.c_str()))ascentVoice[i]=LoadSound(p.c_str());}if(FileExists("assets/audio/mission/boarding.wav"))boarding=LoadSound("assets/audio/mission/boarding.wav");for(int i=0;i<31;++i){auto p="assets/audio/mission/report"+std::to_string(i)+".wav";if(FileExists(p.c_str()))reports[i]=LoadSound(p.c_str());}for(int i=0;i<11;++i){auto p="assets/audio/mission/"+std::to_string(i)+".wav";if(FileExists(p.c_str()))voices[i]=LoadSound(p.c_str());}for(int i=0;i<4;++i){auto p="assets/audio/mission/fx"+std::to_string(i)+".wav";if(FileExists(p.c_str()))effects[i]=LoadSound(p.c_str());}}
 void stop(){for(auto s:ascentVoice)if(s.frameCount)StopSound(s);if(boarding.frameCount)StopSound(boarding);for(auto s:reports)if(s.frameCount)StopSound(s);report=queued=-1;status.clear();for(auto s:voices)if(s.frameCount)StopSound(s);for(auto s:effects)if(s.frameCount)StopSound(s);pending=0;current=-1;}
 void unload(){stop();for(auto s:ascentVoice)if(s.frameCount)UnloadSound(s);ascentVoice={};if(boarding.frameCount)UnloadSound(boarding);boarding={};for(auto s:reports)if(s.frameCount)UnloadSound(s);reports={};for(auto s:voices)if(s.frameCount)UnloadSound(s);for(auto s:effects)if(s.frameCount)UnloadSound(s);voices={};effects={};}
 void update(const View& v,AudioMixer& mixer){auto& f=v.flight;bool reentry=f.returning&&!f.orbit&&!f.landed&&f.heat>100;bool emergency=f.failed||v.astronaut.emergency;unsigned bits=events.update(v.active,{f.launched,f.separated,f.orbit,f.returning,reentry,f.chute,f.landed,v.astronaut.outside,emergency});if(!v.active){altitudeMilestones={};nextRoutine=0;briefing.update(false,0,GetTime());milestones.update(false,false,0,false);if(current>=0||pending||wasActive)stop();wasActive=false;return;}wasActive=true;if(seenAscent!=int(v.ascent.phase)){seenAscent=int(v.ascent.phase);if(seenAscent>0){stop();status=v.ascent.status;textUntil=GetTime()+10;auto s=ascentVoice[seenAscent-1];if(s.frameCount){SetSoundVolume(s,mixer.gain(AudioBus::Mission));PlaySound(s);}}}if(v.ascent.active()){
 int cue=altitudeMilestones.update(8,v.ascent.altitude());
 bool busy=false;for(auto s:ascentVoice)if(s.frameCount&&IsSoundPlaying(s))busy=true;
 if(report>=0&&!IsSoundPlaying(reports[report]))report=-1;
 if(cue>=0)queued=cue;
 if(!busy&&report<0&&queued>=0&&GetTime()>=nextRoutine){int i=queued;queued=-1;status=briefingLines[i];textUntil=GetTime()+10;nextRoutine=GetTime()+45;if(reports[i].frameCount){report=i;SetSoundVolume(reports[i],mixer.gain(AudioBus::Mission));PlaySound(reports[i]);}}
 return;}pending|=bits;if(seenBoarding!=v.boardingSerial){seenBoarding=v.boardingSerial;stop();status="Boarding confirmed. Prepare for departure.";textUntil=GetTime()+10;if(boarding.frameCount){SetSoundVolume(boarding,mixer.gain(AudioBus::Mission));PlaySound(boarding);}}
 int phase=v.surface.active?7:v.descent.active?4:v.execution.homeward?5:v.transfer.active?2:v.transfer.arrived?3:f.returning?6:f.orbit?1:0;
 int cue=briefing.update(true,phase,GetTime());
 int milestone=milestones.update(v.transfer.active,v.execution.homeward,v.transfer.progress(),v.execution.departed);
 if(v.transfer.active)cue=milestone;
 int altitudeCue=altitudeMilestones.update(v.descent.active?4:f.returning&&!f.orbit?6:!f.orbit&&!f.returning&&!v.transfer.active&&!v.transfer.arrived&&f.launched?0:-1,v.descent.active?v.descent.altitude:f.altitude());
 if(altitudeCue>=0)cue=altitudeCue;
 if(cue>=0&&!v.descent.landed&&f.launched&&!f.landed&&!emergency){queued=cue;}
 if(bits||pending||emergency){if(report>=0&&reports[report].frameCount)StopSound(reports[report]);report=-1;}
 if(emergency)queued=-1;
 if(report>=0&&!IsSoundPlaying(reports[report]))report=-1;
if(bits&(1u<<10)){if(current>=0&&voices[current].frameCount)StopSound(voices[current]);current=-1;pending=1u<<10;}
 if(current>=0&&(!voices[current].frameCount||!IsSoundPlaying(voices[current])))current=-1;
 if(current<0&&pending){if(boarding.frameCount)StopSound(boarding);for(auto s:ascentVoice)if(s.frameCount)StopSound(s);for(int i=10;i>=0;--i)if(pending&(1u<<i)){pending&=~(1u<<i);if(voices[i].frameCount){current=i;SetSoundVolume(voices[i],mixer.gain(AudioBus::Mission));PlaySound(voices[i]);}break;}}
 if(current>=0)SetSoundVolume(voices[current],mixer.gain(AudioBus::Mission));
 if(current<0&&!pending&&report<0&&queued>=0&&!emergency&&GetTime()>=nextRoutine&&(!boarding.frameCount||!IsSoundPlaying(boarding))){int i=queued;queued=-1;nextRoutine=GetTime()+45;status=briefingLines[i];textUntil=GetTime()+10;if(reports[i].frameCount){report=i;SetSoundVolume(reports[i],mixer.gain(AudioBus::Mission));PlaySound(reports[i]);}}
 if(report>=0)SetSoundVolume(reports[report],mixer.gain(AudioBus::Mission));
 auto gains=missionEffectGains(f.launched&&!f.failed&&!f.landed&&!v.astronaut.outside&&!v.transfer.active&&!v.transfer.arrived&&f.fuel>0,reentry&&!v.astronaut.outside,v.astronaut.outside,emergency,!f.failed,f.throttle,f.altitude());
 for(int i=0;i<4;++i)if(effects[i].frameCount){if(gains[i]>0){SetSoundVolume(effects[i],mixer.gain(i<2?AudioBus::Rocket:AudioBus::Suit,gains[i]));if(!IsSoundPlaying(effects[i]))PlaySound(effects[i]);}else if(IsSoundPlaying(effects[i]))StopSound(effects[i]);}}
 void subtitle()const{const char* line=boarding.frameCount&&IsSoundPlaying(boarding)?"Boarding confirmed. Prepare for departure.":current>=0?missionLines[current]:report>=0?briefingLines[report]:GetTime()<textUntil?status.c_str():nullptr;if(line&&*line){int fs=std::max(10,std::min(16,GetScreenWidth()/65));int y=GetScreenHeight()-145;DrawRectangle(10,y-5,std::min(GetScreenWidth()-20,MeasureText(line,fs)+12),fs+10,Fade(BLACK,.8f));DrawText(line,16,y,fs,WHITE);}}
};
}
