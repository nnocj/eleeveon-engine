#include "labadi/World.hpp"
#include "labadi/GameplaySystems.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::updateCharacters(){
 for(auto &c:state.characters){
   c.pos=ai::scheduledPosition(c,state.day,state.minute);
 }
}
}
