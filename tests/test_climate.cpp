#include "labadi/Climate.hpp"
#include <cassert>
int main(){
 using namespace labadi;
 assert(phaseOfDay(60)==DayPhase::Night);
 assert(phaseOfDay(330)==DayPhase::Dawn);
 assert(phaseOfDay(500)==DayPhase::Morning);
 assert(phaseOfDay(800)==DayPhase::Afternoon);
 assert(phaseOfDay(1040)==DayPhase::Evening);
 assert(phaseOfDay(1100)==DayPhase::Dusk);
 assert(seasonOfDay(1)==Season::Dry);
 assert(seasonOfDay(50)==Season::LongRains);
 assert(seasonOfDay(83)==Season::ShortDry);
 assert(seasonOfDay(110)==Season::ShortRains);
 assert(climateAt(50,800).daylight==1.0f);
 assert(climateAt(50,120).daylight==0.0f);
 assert(climateAt(25,630).weather==climateAt(25,630).weather);
 return 0;
}
