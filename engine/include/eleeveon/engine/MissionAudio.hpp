#pragma once
#include <array>
#include <algorithm>
namespace eleeveon::engine::space {
enum class MissionCue { Ready, Launch, Separation, Orbit, Return, Reentry, Chute, Landed, EVA, Board, Emergency, Count };
inline constexpr std::array<const char*,11> missionLines={"Mission control. Launch complex ready.","Ignition. Liftoff confirmed.","Stage separation confirmed.","Orbit achieved.","Return sequence initiated.","Atmospheric reentry. Monitor heat shield.","Parachute deployed.","Touchdown confirmed. Welcome home.","Spacewalk initiated. Monitor life support.","Astronaut back aboard.","Warning. Mission emergency."};
struct MissionAudioState { bool launched=false, separated=false, orbit=false, returning=false, reentry=false, chute=false, landed=false, eva=false, emergency=false; };
struct MissionAudioEvents {
 MissionAudioState previous{}; bool active=false;
 unsigned update(bool enabled, MissionAudioState s){if(!enabled){active=false;previous={};return 0;} unsigned mask=0; auto emit=[&](MissionCue c,bool yes){if(yes)mask|=1u<<unsigned(c);};
 emit(MissionCue::Ready,!active||(!s.launched&&previous.launched));
 emit(MissionCue::Launch,s.launched&&!previous.launched);emit(MissionCue::Separation,s.separated&&!previous.separated);emit(MissionCue::Orbit,s.orbit&&!previous.orbit);emit(MissionCue::Return,s.returning&&!previous.returning);emit(MissionCue::Reentry,s.reentry&&!previous.reentry);emit(MissionCue::Chute,s.chute&&!previous.chute);emit(MissionCue::Landed,s.landed&&!previous.landed);emit(MissionCue::EVA,s.eva&&!previous.eva);emit(MissionCue::Board,!s.eva&&previous.eva);emit(MissionCue::Emergency,s.emergency&&!previous.emergency);previous=s;active=true;return mask;}
};
}
