#include "eleeveon/engine/StationInterior.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){StationInterior s;assert(!s.enter(false));assert(s.enter(true));for(int i=0;i<200;++i)s.step(.1,1,1,0);assert(s.x<=1.25f&&s.z<=12);assert(!s.leave());assert(s.enter(true));assert(s.leave());}
