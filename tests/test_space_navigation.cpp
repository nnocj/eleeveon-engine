#include "eleeveon/engine/SpaceNavigation.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();Navigation n;f.launched=true;for(int i=0;i<3000;++i){f.step(.02);n.sample(f);}assert(n.trail.size()>1);auto p=f.p;n.forecast(f);assert(!n.predicted.empty());assert(f.p.x==p.x);assert(n.predicted.size()<=300);}
