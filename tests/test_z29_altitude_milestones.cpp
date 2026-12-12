#include "eleeveon/engine/MissionBriefing.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){AltitudeMilestones m;assert(m.update(0,0)==-1);assert(m.update(0,10000)==20);assert(m.update(0,11000)==-1);assert(m.update(0,100000)==22);assert(m.update(4,20000)==-1);assert(m.update(4,900)==24);assert(m.update(4,90)==25);assert(m.update(8,1000)==26);assert(m.update(6,9000)==30);}
