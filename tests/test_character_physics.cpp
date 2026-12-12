#include "eleeveon/engine/CharacterPhysics.hpp"
#include <cassert>
using eleeveon::engine::CharacterPhysics;
int main(){CharacterPhysics b;b.reset(5);b.step(.016f,5,true);assert(!b.grounded&&b.height>5);float velocity=b.velocity;b.step(.016f,5,false);assert(std::abs((velocity-b.velocity)/.016f-eleeveon::engine::space::zevotuGravity)<1e-4);for(int i=0;i<180;++i)b.step(.016f,5,false);assert(b.grounded&&b.height==5);b.step(.016f,2,false);assert(!b.grounded);for(int i=0;i<180;++i)b.step(.016f,2,false);assert(b.grounded&&b.height==2);assert(!CharacterPhysics::allowsSlope(0,2,1));assert(CharacterPhysics::allowsSlope(2,0,1));}
