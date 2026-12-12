#include "eleeveon/engine/AudioStreamSchedule.hpp"
#include <cassert>
#include <limits>
int main(){using namespace eleeveon::engine;assert(!streamWanted(false,0));assert(streamWanted(false,.01f));assert(streamWanted(true,.0005f));assert(!streamWanted(false,.0005f));assert(!streamWanted(true,0));assert(!streamWanted(true,std::numeric_limits<float>::quiet_NaN()));AudioServiceStats s;s.record(10,2);s.record(55,4);assert(s.ticks==2&&s.late==1&&s.maxGapMs==55&&s.maxServiceMs==4);}
