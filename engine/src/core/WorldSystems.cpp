#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::newMessage(const std::string& text){message_=text;recentEvents_.push_back(text);if(recentEvents_.size()>8)recentEvents_.erase(recentEvents_.begin());}

Character* World::character(const std::string& id){for(auto &c:state.characters)if(c.id==id)return &c;return nullptr;}

const Character* World::character(const std::string& id)const{for(const auto &c:state.characters)if(c.id==id)return &c;return nullptr;}

void World::chooseContent(Content c){state.content=c;newMessage(std::string("Content preference: ")+contentName(c)+" (prototype setting only).");}

void World::chooseLearning(Learning l){state.learning=l;newMessage(std::string("Learning focus: ")+learningName(l));}

bool World::travel(int destination){
 if(destination<0||destination>=int(World::areas().size()))return false;
 if(destination==state.area){newMessage("You are already here.");return false;}
 if(state.money<8){newMessage("Public transport costs 8 coins. Earn some money first.");return false;}
 state.money-=8;advanceMinutes(45);state.area=destination;state.position={140,350};
 newMessage("Arrived at "+currentArea().name+". Fare: 8 coins.");return true;
}
}
