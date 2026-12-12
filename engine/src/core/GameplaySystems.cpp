#include "labadi/GameplaySystems.hpp"
#include <algorithm>
#include <cmath>
namespace labadi {
namespace movement {Vec2 step(Vec2 from,Vec2 in,float speed,float dt){float len=std::hypot(in.x,in.y);if(len<1e-5f||dt<=0)return from;float s=std::max(0.f,speed)*std::min(dt,.25f)/len;return {from.x+in.x*s,from.y+in.y*s};}}
namespace interactions {bool withinRange(Vec2 a,Vec2 b,float r){return r>=0&&distance(a,b)<=r;}}
namespace ai {bool workingNow(const Character& npc,int minute){int h=(minute%1440)/60;return h>=npc.workStart&&h<npc.workEnd;}Vec2 scheduledPosition(const Character& npc,int day,int minute){float stride=workingNow(npc,minute)?18.f:5.f;float t=float(day)*1.1f+float(minute)*.024f+npc.seed*17.f;return {npc.home.x+std::sin(t)*stride,npc.home.y+std::cos(t*.7f)*stride};}}
namespace missions {bool hasEvidence(const WorldState& state,const std::string& id){for(const auto&e:state.evidence)if(e.id==id&&e.discovered)return true;return false;}}
namespace inventory {bool add(std::vector<Item>& bag,const std::string&id,int count){if(id.empty()||count<=0)return false;for(auto&x:bag)if(x.id==id){x.quantity+=count;return true;}bag.push_back({id,count});return true;}bool consume(std::vector<Item>&bag,const std::string&id,int count){if(count<=0)return false;for(auto&x:bag)if(x.id==id&&x.quantity>=count){x.quantity-=count;return true;}return false;}}
namespace environment {int absoluteMinute(int day,int minute){return (std::max(1,day)-1)*1440+minute;}int hour(int minute){return ((minute%1440)+1440)%1440/60;}}
namespace economy {bool canAfford(int balance,int cost){return cost>=0&&balance>=cost;}bool spend(int&balance,int cost){if(!canAfford(balance,cost))return false;balance-=cost;return true;}}
}
