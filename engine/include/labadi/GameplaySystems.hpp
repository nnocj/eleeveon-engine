#pragma once
#include "Types.hpp"
#include <string>
#include <vector>
namespace labadi {
namespace movement {Vec2 step(Vec2 from,Vec2 input,float speed,float dt);}
namespace interactions {bool withinRange(Vec2 a,Vec2 b,float radius);}
namespace ai {bool workingNow(const Character& npc,int minute);Vec2 scheduledPosition(const Character& npc,int day,int minute);}
namespace missions {bool hasEvidence(const WorldState& state,const std::string& id);}
namespace inventory {struct Item {std::string id;int quantity=0;};bool add(std::vector<Item>& bag,const std::string& id,int count);bool consume(std::vector<Item>& bag,const std::string& id,int count);}
namespace environment {int absoluteMinute(int day,int minute);int hour(int minute);}
namespace economy {bool canAfford(int balance,int cost);bool spend(int& balance,int cost);}
namespace persistence {constexpr int CurrentSchema=1;}
}
