#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cmath>

namespace labadi {
struct Vec2 {float x=0,y=0;};
inline float distance(Vec2 a,Vec2 b){return std::hypot(a.x-b.x,a.y-b.y);}
enum class Story {Torman,Bruku,Outlaw,Cruise};
enum class Content {Safer,General,Mature};
enum class Learning {None,Mathematics,Computing,Languages};
enum class Judgment {Unknown,Trusted,Suspect,Excluded};
inline const char* storyName(Story s){switch(s){case Story::Torman:return "GOOD BOY | TORMAN";case Story::Bruku:return "ADVENTURE | BRUKU";case Story::Outlaw:return "BAD BOY | OUTLAW";default:return "CRUISE | FREE LIFE";}}
inline const char* shortStory(Story s){switch(s){case Story::Torman:return "Torman";case Story::Bruku:return "Bruku";case Story::Outlaw:return "Outlaw";default:return "Cruise";}}
inline const char* learningName(Learning l){switch(l){case Learning::Mathematics:return "Mathematics";case Learning::Computing:return "Computing";case Learning::Languages:return "Languages";default:return "None";}}
inline const char* contentName(Content c){switch(c){case Content::Safer:return "Safer";case Content::General:return "General";default:return "Mature";}}
inline const char* judgmentName(Judgment j){switch(j){case Judgment::Trusted:return "Trusted";case Judgment::Suspect:return "Suspected";case Judgment::Excluded:return "Excluded";default:return "Unclassified";}}
struct Personality {int curiosity=50,empathy=50,boldness=50,reliability=50;};
struct Character {
 std::string id,name,role; int homeArea=0; Vec2 home{},pos{}; float seed=0; int workStart=8,workEnd=18; int familiarity=0; int trust=0; bool introduced=false; std::set<std::string> knowledge; std::vector<std::string> memories;
};
struct Appointment {std::string id,title,personId; int dueMinute=0; bool resolved=false,attended=false;};
struct Entry {std::string kind,title,body; int minute=0;};
struct Evidence {std::string id,title,description; bool discovered=false;};
struct StoryProgress {int torman=0,bruku=0,outlaw=0;};
struct WorldState {
 Story story=Story::Cruise; Content content=Content::General; Learning learning=Learning::None;
 int area=0, minute=9*60, day=1; Vec2 position{140,350};
 int money=60; bool ownsCar=false; int workCount=0; int mathScore=0; int computeScore=0; int languageScore=0;
 Personality personality; std::vector<Character> characters; std::vector<Entry> notebook;
 std::vector<Appointment> appointments; std::vector<Evidence> evidence;
 std::map<std::string,Judgment> judgments; StoryProgress progress;
 std::set<std::string> flags;
};
}
