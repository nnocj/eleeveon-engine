#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::advanceMinutes(int n){if(n<=0)return;int minutes=state.minute+n;state.day+=minutes/1440;state.minute=minutes%1440;updateCharacters();resolveAppointments();}

void World::tick(float seconds){
 clockAccumulator_+=std::clamp(seconds,0.f,0.1f)*3.0f;
 if(clockAccumulator_>=1.0f){int whole=int(clockAccumulator_);clockAccumulator_-=whole;advanceMinutes(whole);}
}
}
