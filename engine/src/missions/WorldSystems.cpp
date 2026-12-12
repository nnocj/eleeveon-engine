#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::discover(const std::string& id){
 for(auto &e:state.evidence)if(e.id==id&&!e.discovered){e.discovered=true;journal("Evidence",e.title,e.description);newMessage("Evidence found: "+e.title);return;}
 newMessage("You have already recorded this discovery.");
}

bool World::chooseJudgment(const std::string& id,Judgment j){if(!character(id))return false;state.judgments[id]=j;journal("Judgment","Personal classification",id+" marked "+judgmentName(j)+". This is your opinion, not confirmed guilt.");newMessage("Investigation board updated: "+id+" -> "+judgmentName(j));return true;}

void World::chooseStory(Story s){state.story=s;newMessage(std::string("Gameplay path selected: ")+storyName(s));}
}
