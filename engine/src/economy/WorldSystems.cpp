#include "labadi/World.hpp"
#include "labadi/GameplaySystems.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
bool World::work(){
 if(state.area!=1 && state.area!=3 && state.area!=0){newMessage("Find a workshop, market or cafe for casual work.");return false;}
 state.money+=25;state.workCount++;advanceMinutes(75);state.personality.reliability=std::min(100,state.personality.reliability+1);
 newMessage("Completed a local shift. Earned 25 coins (75 game minutes).");
 if(state.workCount==1) journal("Life","First paycheck","You earned money through a local job.");
 return true;
}

bool World::purchaseCar(){if(state.area!=0){newMessage("Visit the Torman dealership to purchase a car.");return false;}
 if(state.ownsCar){newMessage("You already own a car.");return false;}
 if(distance(state.position,{790,445})>110){newMessage("Stand near the Torman dealership to purchase a car.");return false;}
 if(state.money<350){newMessage("Used car: 350 coins. Your savings: "+std::to_string(state.money));return false;}
 economy::spend(state.money,350);state.ownsCar=true;journal("Property","First vehicle","You purchased a used vehicle for 350 coins.");newMessage("Congratulations! You own a used car.");return true;}
}
