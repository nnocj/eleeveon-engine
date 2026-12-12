#include "eleeveon/engine/MissionBriefing.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){MissionBriefing b;assert(b.update(true,0,0)==0);assert(b.update(true,0,29)==-1);assert(b.update(true,0,30)==-1);assert(b.update(true,5,31)==5);assert(b.update(true,6,32)==6);assert(b.update(false,0,33)==-1);assert(b.update(true,1,34)==1);assert(b.update(true,9,35)==-1);}
