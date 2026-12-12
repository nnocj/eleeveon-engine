#include "labadi/World.hpp"
#include "labadi/GameplaySystems.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::move(Vec2 d,float seconds){
 Vec2 next=movement::step(state.position,d,160.f,seconds);
 state.position.x=std::clamp(next.x,22.f,3600.f-22.f);
 state.position.y=std::clamp(next.y,22.f,2600.f-22.f);
}
}
