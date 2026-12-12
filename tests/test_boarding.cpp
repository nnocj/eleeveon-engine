#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){BoardingTransition b;b.start(true);assert(b.active&&b.seated()==0);assert(!b.step(.325f));assert(b.seated()>.49f&&b.seated()<.51f);assert(b.step(.325f)&&!b.active&&b.seated()==1);b.start(false);assert(b.seated()==1);assert(b.step(1)&&b.seated()==0);auto d=humanDesign(0);auto a=humanPose(d,0,0),r=ridingPose(d,true);auto m=blendHumanPose(a,r,.5f);assert(m.head.y==(a.head.y+r.head.y)*.5f);}
