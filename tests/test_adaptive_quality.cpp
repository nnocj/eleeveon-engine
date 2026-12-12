#include "eleeveon/engine/AdaptiveQuality.hpp"
#include "eleeveon/engine/GraphicsQuality.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine; AdaptiveQuality q;for(int i=0;i<100;++i)q.sample(.1);assert(q.level==-1);assert(graphicsQuality(q.level).actorRange==85);for(int i=0;i<720;++i)q.sample(1./60);assert(q.level==0);q.cycle();assert(q.level==1&&!q.automatic);for(int i=0;i<100;++i)q.sample(.1);assert(q.level==1);q.toggle();for(int i=0;i<100;++i)q.sample(.1);assert(q.level<1);for(int i=0;i<1800;++i)q.sample(1./60);assert(q.level==1);q.cycle();q.cycle();q.cycle();assert(q.level==-1);}
