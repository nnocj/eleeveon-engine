#include "eleeveon/engine/Presentation.hpp"
#include <cassert>
int main(){using P=eleeveon::engine::Presentation; P p;assert(p.phase()==P::Phase::Studio);p.step(1);assert(p.opacity()>0);p.step(3);assert(p.phase()==P::Phase::Engine);p.step(3);assert(p.phase()==P::Phase::Title);P q;q.step(-1);assert(q.elapsed==0);q.skip();assert(q.phase()==P::Phase::Title);}
